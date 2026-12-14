#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace exchange::gateway::protocol{

    inline constexpr std::uint8_t MSG_LOGIN = 0x01;

    inline constexpr std::uint8_t MSG_LOGIN_ACK = 0x02;

    inline constexpr std::uint8_t MSG_HEARTBEAT = 0x03;

    inline constexpr std::uint8_t MSG_NEW_ORDER = 0x10;

    inline constexpr std::uint8_t MSG_NEW_STOP_ORDER = 0x13;

    inline constexpr std::uint8_t MSG_CANCEL_ORDER = 0x11;

    inline constexpr std::uint8_t MSG_MODIFY_ORDER = 0x12;

    inline constexpr std::uint8_t MSG_ORDER_ACCEPTED = 0x20;

    inline constexpr std::uint8_t MSG_ORDER_REJECTED = 0x21;

    inline constexpr std::uint8_t MSG_ORDER_FILLED = 0x22;

    inline constexpr std::uint8_t MSG_ORDER_CANCELED = 0x23;

    inline constexpr std::uint8_t MSG_ORDER_REDUCED = 0x24;

    inline constexpr std::uint8_t MSG_TRADE = 0x25;

    inline constexpr std::uint8_t SIDE_BUY = 0x01;

    inline constexpr std::uint8_t SIDE_SELL = 0x02;

    inline constexpr std::uint8_t ORDER_TYPE_LIMIT = 0x01;

    inline constexpr std::uint8_t ORDER_TYPE_MARKET = 0x02;

    inline constexpr std::uint8_t ORDER_TYPE_ICEBERG = 0x03;

    inline constexpr std::uint8_t ORDER_TYPE_POST_ONLY = 0x04;

    inline constexpr std::uint8_t ORDER_TYPE_STOP = 0x05;

    inline constexpr std::uint8_t ORDER_TYPE_STOP_LIMIT = 0x06;

    inline constexpr std::uint8_t TIME_IN_FORCE_IOC = 0x01;

    inline constexpr std::uint8_t TIME_IN_FORCE_FOK = 0x02;

    inline constexpr std::uint8_t TIME_IN_FORCE_GTC = 0x03;

    inline constexpr std::uint8_t REJECT_DOMAIN_GATEWAY = 0x01;

    inline constexpr std::uint8_t REJECT_DOMAIN_MATCHING = 0x02;

    inline constexpr std::uint8_t REJECT_DOMAIN_RISK = 0x03;

    inline constexpr std::uint8_t SESSION_STATE_CONNECTED = 0x00;

    inline constexpr std::uint8_t SESSION_STATE_ACTIVE = 0x02;

    enum class GatwayrejectionReason : std::uint16_t{
        INVALID_CREDENTIALS = 1,
        NOT_LOGGED_IN = 2,
        SEQUENCE_GAP = 3,
        UNKNOWN_MESSAGE_TYPE = 4,
        INVALID_MESSAGE_LENGTH=5,
        INBOUND_QUEUE_FULL=6,
        INVALID_SIDE=7,
        INVALID_ORDER_TYPE=8,
        INVALID_TIME_IN_FORCE=9,
        RECEIVE_BUFFER_OVERFLOW=10,
        SEND_BUFFER_OVERFLOW=11,
        ALREADY_LOGGED_IN=12,

    };

    static_assert(std::is_trivially_copyable_v<GatwayrejectionReason>);

    struct __attribute__((packed)) MessageHeader{
        std::uint16_t length;
        std::uint8_t msg_type;
        std::uint32_t sequence;
        std::uint64_t client_request_id;
    };

    struct __attribute__((packed)) LoginMsg{
        MessageHeader header;
        char username[16];
        char password[16];
    };

    struct __attribute__((packed)) LoginAckMsg{
        MessageHeader header;
        std::uint32_t participant_id;
        std::uint8_t session_state;
    };

    struct __attribute__((packed)) HeartbeatMsg{
        MessageHeader header;
    };

    struct __attribute__((packed)) NewOrderMsg{
        MessageHeader header;
        std::uint64_t order_id;
        char symbol[8];
        std::uint8_t side;
        std::int64_t price;
        std::uint32_t quantity;
        std::uint8_t order_type;
        std::uint8_t time_in_force;
        std::uint32_t display_qty;
    };

    struct __attribute__((packed))NewStopOrderMsg{
        MessageHeader header;
        std::uint64_t order_id;
        char symbol[8];
        std::uint8_t side;
        std::int64_t price;
        std::uint32_t quantity;
        std::uint8_t order_type;
        std::uint8_t time_in_force;
        std::int64_t trigger_price;
    };

    struct __attribute__((packed))CancelOrderMsg{
        MessageHeader header;
        std::uint64_t order_id;
        char symbol[8];
    };

    struct __attribute__((packed))ModifyOrderMsg{
        MessageHeader header;
        std::uint64_t order_id;
        char symbol[8];
        std::int64_t new_price;
        std::uint32_t new_quantity;
    };
    
    struct __attribute__((packed)){
        MessageHeader header;
    };
    struct __attribute__((packed)){
        MessageHeader header;
    };
    struct __attribute__((packed)){
        MessageHeader header;
    };
    struct __attribute__((packed)){
        MessageHeader header;
    };
    struct __attribute__((packed)){
        MessageHeader header;
    };
    struct __attribute__((packed)){
        MessageHeader header;
    };

    



}