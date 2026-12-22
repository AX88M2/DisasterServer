#pragma once

#include "Core/Exceptions.hpp"
#include "Core/Log.hpp"

namespace DisasterServer
{
    class MapController;
    class CommandController;
    class StateController;
    class Server;
    class Client;

    enum class ArgumentError {
        InvalidBool,
        InvalidNumber,
        TrailingCharacters,
        InvalidStream,
    };

    class CommandArguments {
        std::vector<std::string> arguments;
    public:
        explicit CommandArguments(std::vector<std::string> arguments) : arguments(std::move(arguments)) {}

        /**
         * @details Счёт параметров в аргументе id, начинается с нуля.
         * @tparam T Тип данных
         * @param id Порядковый id аргумента
         * @param defaultValue Значения по умолчанию
         * @return Возвращает значения аргумента, но если его не удалось получить и в defaultValue ничего указано, то вернётся std::nullopt
         */
        template <typename T>
        std::optional<T> get(size_t id, std::optional<T> defaultValue = std::nullopt) {
            if (id >= arguments.size()) {
                return defaultValue;
            }

            auto parsed = parseArgument<T>(arguments[id]);
            if (!parsed) {
                LOG_ERROR("Failed get argument [{}]: '{}' (err={})", id, arguments[id], std::to_underlying(parsed.error()));
                return defaultValue;
            }

            return std::move(*parsed);
        }

        /**
         * @details Счёт параметров в аргументе id, начинается с нуля.
         * @tparam T Тип данных
         * @param id Порядковый id аргумента
         * @param defaultValue Значения по умолчанию
         * @return Возвращает значения аргумента, но если его не удалось получить то вернёт defaultValue
         */
        template <typename T>
        T getOr(size_t id, T defaultValue) {
            return this->get<T>(id, defaultValue).value_or(std::move(defaultValue));
        }

        [[nodiscard]] size_t size() const noexcept { return arguments.size(); }
        [[nodiscard]] bool empty() const noexcept { return arguments.empty(); }

    private:
        template <typename T>
        std::expected<T, ArgumentError> parseArgument(std::string_view raw) {
            using Target = std::decay_t<T>;

            if constexpr (std::same_as<Target, std::string_view>) return raw;
            else if constexpr (std::same_as<Target, std::string>) return std::string(raw);
            else if constexpr (std::same_as<Target, bool>) {
                constexpr std::array truthy { "1", "true", "TRUE" };
                constexpr std::array falsy { "0", "false", "FALSE" };

                if (std::ranges::contains(truthy, raw)) return true;
                if (std::ranges::contains(falsy, raw)) return false;

                return std::unexpected(ArgumentError::InvalidBool);
            } else if constexpr (std::integral<Target> || std::floating_point<Target>) {
                Target value {};

                const auto [ptr, ec] = std::from_chars(raw.data(), raw.data() + raw.size(), value);

                if (ec != std::errc {}) return std::unexpected(ArgumentError::InvalidNumber);
                if (ptr != raw.data() + raw.size()) return std::unexpected(ArgumentError::TrailingCharacters);

                return value;
            } else if constexpr (std::is_enum_v<Target>) {

                return parseArgument<std::underlying_type_t<Target>>(raw).transform([](auto v) {
                    return static_cast<Target>(v);
                });

            } else {
                Target value {};
                std::istringstream iss { std::string(raw) };

                if (iss >> value && (iss >> std::ws).eof())
                    return value;

                return std::unexpected(ArgumentError::InvalidStream);
            }
        }
    };

    class Command {
        friend class CommandController;
    protected:
        Server &server;
        StateController &stateController;
        MapController &mapController;
    private:
        std::string name;
    public:
        explicit Command(Server &server, StateController &stateController, MapController &mapController, std::string command) :
            server(server), stateController(stateController), mapController(mapController),  name(std::move(command)) {}

        virtual ~Command() = default;

        virtual void execute(Client &client, CommandArguments &args) = 0;
    };
}
