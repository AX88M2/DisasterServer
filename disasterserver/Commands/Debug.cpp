#include "Debug.hpp"

#include "Server.hpp"

using namespace DisasterServer;
using namespace DisasterServer::Commands;

Debuging::Debuging(Server &server, StateController &stateController, MapController &mapController) : Command(server, stateController, mapController, "debug") {
}

Debuging::~Debuging() = default;

void Debuging::execute(Client &client, CommandArguments &args) {
    if (!client.isOperator()) {
        this->server.sendMessage(client, "{}мяу сюка :3", CLRCODE_PUR);
        return;
    }

    enum class TestEnum {
        West,
        Test,
        Root,
        World
    };

    auto one = args.getOr<std::string>(0, "");
    auto two = args.getOr<bool>(1, false);
    auto tree = args.getOr<float>(2, 0.0);
    auto four = args.getOr<TestEnum>(3, TestEnum::West);

    this->server.sendMessage(client, "1: {}", one);
    this->server.sendMessage(client, "2: {}", two);
    this->server.sendMessage(client, "3: {}", tree);
    this->server.sendMessage(client, "4: {}", static_cast<int>(four));
}
