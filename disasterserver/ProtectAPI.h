#pragma once

#include <cstdint>
#include <iostream>

#if !defined(EXPORT_)
#if defined(_WIN32)
#define EXPORT_ __declspec(dllexport)
#elif defined(__GNUC__)
#define EXPORT_ __attribute__((visibility("default")))
#else
#define EXPORT_
#endif
#endif

#define PROTECT_ENTRYPOINT extern "C" void EXPORT_ InitializeProtection(ProtectHandle* api)


class Vector2
{
public:
    float x = 0;
    float y = 0;

    constexpr explicit Vector2() noexcept = default;

    constexpr explicit Vector2(float x, float y) noexcept : x(x), y(y) {}

    [[nodiscard]]
    float length() const noexcept {
        return std::sqrt(x * x + y * y);
    }

    [[nodiscard]]
    float distance(const Vector2& other) const noexcept {
        const float dx = other.x - x;
        const float dy = other.y - y;

        return std::sqrt(dx * dx + dy * dy);
    }

    [[nodiscard]]
    constexpr Vector2 direction(const Vector2& other) const noexcept {
        return Vector2(sign(x - other.x), sign(y - other.y));
    }

    [[nodiscard]]
    constexpr Vector2 lerp(const Vector2& other, float factor) const noexcept {
        return Vector2(
            x * (1.0f - factor) + other.x * factor,
            y * (1.0f - factor) + other.y * factor
        );
    }

    [[nodiscard]]
    Vector2 normalized() const noexcept {
        const float len = length();

        if (len == 0.0f)
            return Vector2();

        return Vector2(x / len, y / len);
    }

    constexpr Vector2 operator+(const Vector2& other) const noexcept {
        return Vector2(x + other.x, y + other.y);
    }

    constexpr Vector2 operator-(const Vector2& other) const noexcept {
        return Vector2(x - other.x, y - other.y);
    }

    constexpr Vector2 operator*(float scalar) const noexcept {
        return Vector2(x * scalar, y * scalar);
    }

    constexpr Vector2 operator/(float scalar) const noexcept {
        return Vector2(x / scalar, y / scalar);
    }

    constexpr Vector2& operator+=(const Vector2& other) noexcept {
        x += other.x;
        y += other.y;
        return *this;
    }

    constexpr Vector2& operator-=(const Vector2& other) noexcept {
        x -= other.x;
        y -= other.y;
        return *this;
    }

    constexpr Vector2& operator*=(float scalar) noexcept {
        x *= scalar;
        y *= scalar;
        return *this;
    }

    constexpr Vector2& operator/=(float scalar) noexcept {
        x /= scalar;
        y /= scalar;
        return *this;
    }

    constexpr bool operator==(const Vector2&) const noexcept = default;

    static constexpr float sign(float value) noexcept {
        return value > 0.0f ? 1.0f : value < 0.0f ? -1.0f : 0.0f;
    }
};

constexpr Vector2 operator*(float scalar, const Vector2& vector) noexcept {
    return vector * scalar;
}

struct ProtectHandle;
struct Client;

typedef uint16_t ClientId;
typedef bool (*Callback)(Client*, void*);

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

struct AuthTicket {
    uint32_t type = 0;
    uint8_t	keyA = 0;
    uint8_t	keyB = 0;
};

struct Client {
    ClientId id;
    Player* player;
    bool verified;
    bool in_game;
    bool op;
    bool ready;
    bool isModifiedClient;
    AuthTicket* authTicket;
};