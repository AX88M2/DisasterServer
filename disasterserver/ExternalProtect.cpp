#include "ExternalProtect.hpp"

#include "Configuration.hpp"
#include "Application.hpp"
#include "Client.hpp"

using namespace DisasterServer;

namespace API
{
    typedef void(*InitializeProtection)(ProtectAPI::ProtectHandle *handle);

    static void setCallback(ProtectAPI::CallbackIds id, ProtectAPI::Callback callback) {
        ExternalProtect::getInstance().setCallback(id, callback);
    }

    static void resetCallback(ProtectAPI::CallbackIds id) {
        ExternalProtect::getInstance().resetCallback(id);
    }
}

ExternalProtect::ExternalProtect() {
}

ExternalProtect::~ExternalProtect() = default;

void ExternalProtect::initialize() {
    const auto &config = Application::getInstance().getConfigManager();

    if (config.server().extendedLibrary.empty()) {
        return;
    }

    lib = std::make_shared<DynamicLibLoader>(config.server().extendedLibrary);

    if (!lib->isValid()) {
        LOG_ERROR("Failed load ExternalProtect library: {}", lib->getError());
        return;
    }

    const auto initializeProtectionFunc = lib->getSymbol<API::InitializeProtection>("InitializeProtection");

    if (initializeProtectionFunc == nullptr) {
        LOG_ERROR("The entry point \"InitializeProtection\" was not found");
        return;
    }

    ProtectAPI::ProtectHandle api {
        .SetCallback = API::setCallback,
        .ResetCallback = API::resetCallback
    };

    initializeProtectionFunc(&api);
}

void ExternalProtect::setCallback(ProtectAPI::CallbackIds id, ProtectAPI::Callback callback) {
    std::lock_guard lock(mutex);

    callbacks[id] = callback;
}

void ExternalProtect::resetCallback(ProtectAPI::CallbackIds id) {
    std::lock_guard lock(mutex);

    callbacks[id] = defaultCallback;
}

bool ExternalProtect::invoke(const ProtectAPI::CallbackIds id, Client &client, void *data) {
    std::function<bool(ProtectAPI::Client *, void*)> callback = nullptr;

    {
        std::lock_guard lock(mutex);

        const auto it = callbacks.find(id);
        callback = it != callbacks.end() && it->second ? it->second : defaultCallback;

        ProtectAPI::Client c {
            .id = client.getId(),
            .verified = client.isVerified(),
            .in_game = client.isInGame(),
            .op = client.isOperator(),
            .ready = client.isReady(),
            .isModifiedClient = client.isModified(),
            .authTicket = &client.getTicketAuth()
        };

        if (client.isInGame()) {
            ProtectAPI::Player p {
                .startPosition = client.getPlayer().getStartPosition(),
                .position = client.getPlayer().getPosition()
            };
            c.player = &p;
        }

        return callback ? callback(&c, data) : false;
    }
}
