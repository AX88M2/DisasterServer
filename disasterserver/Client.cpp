#include "Client.hpp"

#include <cassert>
#include <utility>

#include "Server.hpp"
#include "Core/Log.hpp"
#include "Packet.hpp"
#include "States/GameState.hpp"
#include "States/LobbyState.hpp"

using namespace DisasterServer;

Client::Client(Server *server, StateController &stateController, ENetPeer *peer, clientId incomingPeerID, std::string ip) :
    id(incomingPeerID),
    ip(std::move(ip)),
    peer(peer),
    server(server),
    stateController(stateController),
    character(std::make_shared<Characters::None>(*server, *this))
{}

void Client::resetPlayer() {
    player.reset();
    player = std::make_shared<Player>();
}

bool Client::identity(Packet &packet) {
    assert(id > 0);

    if (packet.getType() != PacketType::IDENTITY) {
        this->disconnect(DisconnectReason::OTHER, "type != PacketType::IDENTITY");
        return false;
    }

    shouldTimeout = true;
    isModifiedClient = false;

    const uint16_t buildVersion = packet.read<uint16_t>();
    const int32_t serverIndex = packet.read<int32_t>();
    this->nickname = std::format("{}~", packet.readString());
    this->udid = packet.readString();
    this->lobbyIcon = packet.read<uint8_t>();
    this->pet = packet.read<int8_t>();
    this->op = server->getApp().getStorage().isOperator(*this);

    const uint64_t timeout = server->checkTimeout(*this);

    struct Params {
        uint64_t rawKeyA = 0;
        uint64_t rawKeyB = 0;
    } params = {};

    params.rawKeyA = packet.read<uint64_t>();
    params.rawKeyB = packet.read<uint64_t>();

    isModifiedClient = ExternalProtect::getInstance().invoke(ProtectAPI::CallbackIds::VALIDATE_TOKEN_CLIENT, *this, &params);

    this->in_game = stateController.isState<LobbyState>();
    this->exeChance = 1 + static_cast<uint8_t>(server->getRandom().nextInt(0, 4));

    if (this->server->getClients().size() >= MAX_PLAYERS) {
        this->disconnect(DisconnectReason::LOBBYFULL);
        return false;
    }

    if (buildVersion != BUILD_VERSION) {
        this->disconnect(DisconnectReason::VERMISMATCH);
        return false;
    }

    if (nickname.length() >= 30) {
        this->disconnect(DisconnectReason::OTHER, "Your nickname is too long! (30 characters max)");
        return false;
    }

    if (udid.empty()) {
        this->disconnect(DisconnectReason::OTHER, "You must have a UDID!");
        return false;
    }

    const bool isBanned = server->getApp().getStorage().isBanned(*this);

    if (!identityProcess(ip, isBanned, timeout, serverIndex == -1)) {
        return false;
    }

    LOG_INFO("{} (id {}) joined.", this->nickname, id);
    LOG_INFO("	IP: {}", ip);
    LOG_INFO("	UID: {}", this->udid);
    LOG_INFO("	BuildVersion: {}", buildVersion);
    LOG_INFO("	Modified: {}", isModifiedClient);

    this->verified = true;

    return true;
}

bool Client::identityProcess(const std::string &addr, bool isBanned, const uint64_t timeout, bool doTimeout) {
    if (isBanned) {
        LOG_INFO("{} banned by host (id {}, ip {})", nickname, id, addr);
        this->disconnect(DisconnectReason::BANNEDBYHOST);
        return false;
    }

    if (this->server->getClients().size() >= MAX_PLAYERS) {
        this->disconnect(DisconnectReason::LOBBYFULL);
        return false;
    }

    if (doTimeout && timeout != 0) {
        const time_t now = time(nullptr);
        const time_t val = timeout - now;
        if (val > 0) {
            LOG_INFO("{} is rate-limited (id {}, ip {})", nickname, id, addr);
            this->disconnect(DisconnectReason::RATELIMITED);
            return false;
        }

        server->revokeTimeout(*this);
    }

    if (!this->stateController.playerJoined(*this)) {
        shouldTimeout = false;
        this->disconnect(DisconnectReason::OTHER, "Report this to dev: stateController.playerJoined() != true");
        return false;
    }

    Packet packet(PacketType::SERVER_IDENTITY_RESPONSE);
    packet.write<uint8_t>(stateController.isState<LobbyState>());
    packet.write<clientId>(id);
    packet.send(*this, true);

    // If in queue, do following
    if (!in_game) {

        // For icons
        for (auto &client : this->server->getClients()) {
            if (client->getId() == id) {
                continue;
            }

            Packet pack(PacketType::SERVER_WAITING_PLAYER_INFO);
            pack.write<uint8_t>(stateController.isState<GameState>() && client->in_game);
            pack.write<clientId>(client->getId());
            pack.writeString(client->getNickname());

            if (stateController.isState<GameState>() && client->in_game) {
                auto state = stateController.getState<GameState>();
                pack.write<uint8_t>(state->getExe() == client->getId());
                pack.write<uint8_t>(state->getExe() == client->getId() ? static_cast<uint8_t>(client->getExeCharacter()) : static_cast<uint8_t>(client->getSurvCharacter()));
            } else {
                pack.write<uint8_t>(lobbyIcon);
            }

            pack.send(*this, true);
        }

        // For other players in queue
        Packet pack(PacketType::SERVER_WAITING_PLAYER_INFO);
        pack.write<uint8_t>(0);
        pack.write<clientId>(id);
        pack.writeString(nickname);
        pack.write<uint8_t>(lobbyIcon);
        this->server->broadcastEx(pack, true, id);

        this->server->sendMessage(*this, "|build from &{} @{}~", __DATE__, __TIME__);
        this->server->sendMessage(*this, "|type .help for command list~");

        const auto motd = this->server->getApp().getConfigManager().server().motd;
        if (!motd.empty()) {
            this->server->sendMessage(*this, motd);
        }

        if (this->isOperator()) {
            this->server->sendMessage(*this, "{}you're an operator on this server{}", CLRCODE_GRN, CLRCODE_RST);
        }

        if (stateController.isState<GameState>()) {
            const auto state = stateController.getState<GameState>();
            if (state != nullptr) {
                this->server->sendMessage(*this, "map: {}{}{}", CLRCODE_GRN, state->getCurrentMap()->getName(), CLRCODE_RST);
            }
        }
    }

    return true;
}

bool Client::received(Packet &packet) {
    if (id == 0) {
        return false;
    }

    return this->stateController.handle(*this, packet);
}

void Client::disconnect(DisconnectReason reason, const std::string &message) {
    if (disconnecting) {
        return;
    }

    if (reason == DisconnectReason::OTHER && !message.empty()) {
        Packet packet(PacketType::SERVER_PLAYER_FORCE_DISCONNECT);
        packet.write<DisconnectReason>(reason);
        packet.writeString(message);
        packet.send(*this, true);
        enet_peer_disconnect_later(peer, static_cast<uint32_t>(reason));
    } else {
        enet_peer_disconnect(peer, static_cast<uint32_t>(reason));
    }

    if (message.empty()) {
        LOG_INFO("Disconnected id {} {}: No text.", id, toStringDisconnectReason(reason));
    } else {
        LOG_INFO("Disconnected id {} {}: {}.", id, toStringDisconnectReason(reason), message);
    }

    disconnecting = true;
}
