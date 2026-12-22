#include "Lobby.hpp"

#include "Server.hpp"

using namespace DisasterServer;
using namespace DisasterServer::Commands;

Lobby::Lobby(Server &server, StateController &stateController, MapController &mapController) : Command(server, stateController, mapController, "lobby") {
}

Lobby::~Lobby() = default;

void Lobby::execute(Client &client, CommandArguments &args) {
    auto config = this->server.getApp().getConfigManager().server();
    const auto ind = args.get<int>(0);

    const std::string error = std::format("{}lobby should be between 1 and {}", CLRCODE_RED, config.lobby_count);

    if (!ind.has_value()) {
        this->server.sendMessage(client, error);
        return;
    }

    if (ind < 1 || ind > config.port) {
        this->server.sendMessage(client, error);
        return;
    }

    Packet pack(PacketType::SERVER_LOBBY_CHANGELOBBY);
    uint32_t port = config.port + (*ind - 1);
    pack.write<uint32_t>(port);

    if (!pack.send(client, true)) {
        LOG_WARN("Failed to send lobby change packet to {} (id {})", client.getNickname(), client.getId());
    }
}
