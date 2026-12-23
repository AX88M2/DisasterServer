#pragma once

#include "Client.hpp"
#include "ExternalProtect.hpp"
#include "Core/Singleton.hpp"
#include "Util/DynamicLibLoader.hpp"

namespace DisasterServer
{
    class Configuration;
    class Client;

    namespace ProtectAPI
    {
        struct ProtectHandle;
        struct Client;

        typedef uint16_t ClientId;
        typedef bool (*Callback)(Client *, void *);

        enum class CallbackIds : int {
            CREATE_TOKEN_CLIENT,
            VALIDATE_TOKEN_CLIENT,
            VALIDATE_PALETTE,
            COUNT
        };

        struct ProtectHandle {
            void(*SetCallback)(CallbackIds idCallback, Callback);
            void(*ResetCallback)(CallbackIds idCallback);
        };

        struct Player {
            Vector2 startPosition;
            Vector2 position;
        };

        struct Client {
            ClientId id;
            Player *player;
            bool verified;
            bool in_game;
            bool op;
            bool ready;
            bool isModifiedClient;
            AuthTicket *authTicket;
        };
    }

    class ExternalProtect : public Singleton<ExternalProtect> {
        friend class Singleton;

        static bool defaultCallback(ProtectAPI::Client *, void*) {
            return true;
        }

        std::mutex mutex;
        std::shared_ptr<DynamicLibLoader> lib = nullptr;
        std::unordered_map<ProtectAPI::CallbackIds, std::function<bool(ProtectAPI::Client*, void*)>> callbacks
        {
            { ProtectAPI::CallbackIds::CREATE_TOKEN_CLIENT, defaultCallback },
            { ProtectAPI::CallbackIds::VALIDATE_TOKEN_CLIENT, defaultCallback },
            { ProtectAPI::CallbackIds::VALIDATE_PALETTE, defaultCallback },
        };
    public:
        ExternalProtect();
        ~ExternalProtect();

        void initialize();

        void setCallback(ProtectAPI::CallbackIds id, ProtectAPI::Callback callback);
        void resetCallback(ProtectAPI::CallbackIds id);
        bool invoke(ProtectAPI::CallbackIds id, Client &client, void *);
    };
}
