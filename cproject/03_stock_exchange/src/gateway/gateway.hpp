#pragma once

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
// #include<sys/eventfd.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <array>
#include <atomic>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include <span>
#include <string_view>
#include <vector>

#include "core/clock.hpp"
#include "core/spsc_queue.hpp"
#include "gateway/protocol.hpp"
#include "gateway/session.hpp"
#include "matching/events.hpp"
#include "risk/risk_gateway.hpp"

namespace exchange::gateway{

    inline constexpr std::size_t DEFAULT_OUTBOUND_QUEUE_CAPACITY = 16'384;

    inline constexpr std::size_t DEFAULT_PENDING_REQUEST_CAPACITY = 65'536;

    using OutboundEventQueue =core::SPSCQueue<matching::Event, DEFAULT_OUTBOUND_QUEUE_CAPACITY>;

    using RiskRejectQueue = risk::RiskRejectQueue;

    inline constexpr std::size_t DEFAULT_ORDER_ROUTE_CAPACITY = 1'048'576;

    inline constexpr std::size_t DEFAULT_SESSION_FD_CAPACITY = 65'536;

    inline constexpr int DEFAULT_LISTEN_BACKLOG = 256;

    inline constexpr std::size_t KQUEUE_EVENT_BATCH = 512;
    inline constexpr std::size_t EPOLL_EVENT_BATCH = 512;

    inline constexpr std::size_t SOCKET_READ_CHUNK_BYTES = 8'192;

    class Gateway : public SessionEventSink
    {
        public:

        Gateway(): sessions_by_fd_(DEFAULT_SESSION_FD_CAPACITY), active_fd_positions_(DEFAULT_SESSION_FD_CAPACITY,INVALID_ACTIVE_FD_POSITION){

            active_fds_.reserve(DEFAULT_SESSION_FD_CAPACITY);
        }

        Gateway(const Gateway&)= delete;
        Gateway& operator=(const Gateway&) = delete;

        Gateway(const Gateway&&)= delete;
        Gateway& operator=(const Gateway&&) = delete;

        ~Gateway(){
            shutdown();
        }

        [[nodiscard]] bool start(std::uint16_t port,std::string_view bind_address ="127.0.0.1") noexcept{
            if(listen_fd_ != -1 || epoll_fd_ != -1){
                return false;
            }

            listen_fd_=::socket(AF_INET,SOCK_STREAM,0);
            if(listen_fd_ == -1){
                return false;
            }

            if(!set_non_blocking(listen_fd_)){
                shutdown();
                return false;
            }

            int reuse_addr = 1;
            const int socket_opt_result=::setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &reuse_addr,sizeof(reuse_addr));
            if( socket_opt_result== -1) {
                shutdown();
                return false;
            }
            // 0 means successfully set option

            sockaddr_in address{};

            address.sin_family = AF_INET;
            address.sin_port = htons(port);

            const int inet_pton_result = ::inet_pton(AF_INET,bind_address.data(),&address.sin_addr);

            if (inet_pton_result != 1)
            {
                shutdown();
                return false;
            }
            // 1 means successfully converted IP address

            const int bind_result = ::bind(listen_fd_,reinterpret_cast<const sockaddr *>(&address),sizeof(address));

            if (bind_result == -1)
            {
                shutdown();
                return false;
            }
            // 0 means successfully bind socket

            const int listen_result = ::listen(listen_fd_,DEFAULT_LISTEN_BACKLOG);

            if (listen_result == -1) {
                shutdown();
                return false;
            }
            // 0 means successfully started listening


            epoll_fd_ = ::epoll_create1(EPOLL_CLOEXEC);
            if (epoll_fd_ == -1) {
                shutdown();
                return false;
            }

            

        }

        private:
            int listen_fd_{-1};
            int epoll_fd_{-1};

            std::uint16_t listening_port_{0};
            std::atomic<bool> running_{false};

            static constexpr std::size_t INVALID_ACTIVE_FD_POSITION = static_cast<std::size_t>(-1);

            std::vector<std::unique_ptr<Session>>sessions_by_fd_;
            std::vector<int>active_fds_;
            std::vector<std::size_t> active_fd_positions_;

            SendBufferBlockPool send_block_pool_{};

            InboundOrderQueue inbound_queue_{};
            OutboundEventQueue outbound_queue_{};

            RiskRejectQueue risk_reject_queue_{};
            core::LogicalClock inbound_clock_{};

            core::ParticipantId next_participant_id{1};
            PendingRequestQueue pending_requests_{};
            OrderRouteTable order_routes_{};
            SessionAuthenticator *authenticator_{nullptr};

    };
}
