#pragma once

#include<algorithm>
#include<array>
#include<cerrno>
#include<cstddef>
#include<cstdint>
#include<cstring>
#include<string_view>
#include<sys/socket.h>
#include<unistd.h>

#include<core/clock.hpp>
#include<core/spsc_queue.hpp>
#include<core/types.hpp>
#include<gateway/protocol.hpp>
#include<gateway/send_buffer_pool.hpp>
#include<matching/matching_engine.hpp>

namespace exchange::gateway{
    inline constexpr std::size_t DEFAULT_INBOUND_QUEUE_CAPACITY=16384;
    
    using InboundOrderQueue=core::SPSCQueue<matching::InboundOrder,DEFAULT_INBOUND_QUEUE_CAPACITY>;

    inline constexpr core::Timestamp HEARTBEAT_SEND_INTERVAL_NS=5'000'000'000ULL;

    inline constexpr core::Timestamp HEARTBEAT_DISCONNECT_INTERVAL_NS=15'000'000'000ULL;

    class SessionEventSink{
        public:
        virtual ~SessionEventSink()= default;

        [[nodiscard]] virtual std::uint32_t register_request(int socket_fd,const matching::InboundOrder& order,std::uint8_t request_msg_type, std::uint64_t client_request_id)=0;

        virtual void cancel_request(std::uint32_t request_token)noexcept =0;

    };

    class SessionAuthenticator{
        public:
        virtual ~SessionAuthenticator()=default;
        
        virtual bool authenticate(std::string_view username,std::string_view password,core::ParticipantId& participant_id) noexcept =0;
    };

    enum class SessionState:uint8_t {
        CONNECTED=protocol::SESSION_STATE_CONNECTED,
        ACTIVE=protocol::SESSION_STATE_ACTIVE,
        DISCONNECTED=0x03,
    };

    enum class SendFlushResult:std::uint8_t{
        FLUSHED,
        WOULD_BLOCK,
        SOCKET_ERROR,
    };

    class Session{
        public:
        Session(int socket_fd,InboundOrderQueue& inbound_queue,
        core::ParticipantId* next_participant_id,
        core::LogicalClock* inbound_clock,
        SessionEventSink* event_sink=nullptr,
        SessionAuthenticator* authenticator=nullptr,
        SendBufferBlockPool* send_block_pool=nullptr)noexcept: socket_fd(socket_fd),last_heartbeat_recv_(core::steady_timestamp_now()),last_heartbeat_sent_(last_heartbeat_recv_),
        inbound_queue_(inbound_queue),
        next_participant_id_(next_participant_id),
        inbound_clock_(inbound_clock),
        event_sink_(event_sink),
        authenticator_(authenticator),
        send_block_pool_(send_block_pool) {}

        Session(const Session&)=delete;
        Session& operator=(const Session&)=delete;
        Session(Session&&)=delete;
        Session& operator=(Session&&)=delete;

        ~Session(){
            release_all_send_blocks();
        }

        void on_data_received(const std::uint8_t* data,std::size_t len) noexcept{
            if(state_ == SessionState::DISCONNECTED){
                return;
            }
            
            std::size_t copied=0;
            while(copied<len){
                if(recv_size_==recv_buffer_.size())[[unlikely]]{
                   parse_messages(); 
                   if(recv_size_==recv_buffer_.size()){
                        send_gateway_reject(0,0,protocol::GatwayrejectionReason::RECEIVE_BUFFER_OVERFLOW,0);
                        disconnect_requested_=true;
                        state_=SessionState::DISCONNECTED;
                        return;
                   }
                }

                const std::size_t available=recv_buffer_.size() - recv_size_;
                const std::size_t chunk=std::min(available,len-copied);

                std::memcpy(recv_buffer_.data()+recv_size_,data+copied,chunk);
                recv_size_+=chunk;
                copied+=chunk;

                parse_message();

                if(disconnect_requested_){
                    return;
                }

            }
        }

        void send_message(const protocol::MessageHeader* msg)noexcept{
            if(state_ == SessionState::DISCONNECTED){
                return;
            }

            const std::size_t message_length=msg->length;
            compact_inline_send_buffer();
            if(message_length==0 || message_length> SEND_BLOCK_PAYLOAD_BYTES)[[unlikely]]{
                disconnect_requested_=true;
                state_=SessionState::DISCONNECTED;
                return;
            }

            std::uint8_t* write_ptr=reserve_outbound_bytes(message_length);
            if(write_ptr==nullptr)[[unlikely]]{
                disconnect_requested_=true;
                state_=SessionState::DISCONNECTED;
                return;
            }

            std::memcpy(write_ptr,msg,message_length);

            auto outbound_header=protocol::decode<protocol::MessageHeader>(write_ptr);
            outbound_header.sequence=send_seq_++;

            protocol::encode(outbound_header,write_ptr);

            if(flush_send_buffer()== SendFlushResult::SOCKET_ERROR){
                disconnect_requested_=true;
                state_=SessionState::DISCONNECTED;
            }
        }

        void on_login(const protocol::LoginMsg& msg)noexcept{
            if(state_ ==SessionState::ACTIVE){
                send_gateway_reject(0,protocol::MSG_LOGIN,protocol::GatwayrejectionReason::ALREADY_LOGGED_IN,msg.header.client_request_id);
                return;
            }

            if(!has_non_empty_text(msg.username,sizeof(msg.username))){
                send_gateway_reject(0,protocol::MSG_LOGIN,protocol::GatwayrejectionReason::INVALID_CREDENTIALS,msg.header.client_request_id);
                return;
            }

            const std::string_view username=field_text_view(msg.username,sizeof(msg.username));
            const std::string_view password=field_text_view(msg.password,sizeof(msg.password));

            if(authenticator_ != nullptr){
                if(!authenticator_->authenticate(username,password,participant_id_)){
                    send_gateway_reject(0,protocol::MSG_LOGIN,protocol::GatwayrejectionReason::INVALID_CREDENTIALS,msg.header.client_request_id);
                    return;
                }
            }else{
                participant_id_=(*next_participant_id_)++;
            }

            protocol::LoginAckMsg ack{
                .header=protocol::make_header<protocol::LoginAckMsg>(protocol::MSG_LOGIN_ACK,0,msg.header.client_request_id),
                .participant_id=participant_id_,
                .session_state= protocol::SESSION_STATE_ACTIVE,
            };

            state_=SessionState::ACTIVE;
            send_message(&ack.header);

        }

        void check_heartbeat(core::Timestamp now) noexcept{
            if(state_==SessionState::DISCONNECTED){
                return;
            }
            const core::Timestamp silence = now - last_heartbeat_recv_;
            if(silence >= HEARTBEAT_DISCONNECT_INTERVAL_NS){
                disconnect_requested_=true;
                state_=SessionState::DISCONNECTED;
                return;
            }

            const core::Timestamp since_last_heartbeat=now - last_heartbeat_sent_;
            if(silence >= HEARTBEAT_SEND_INTERVAL_NS && since_last_heartbeat>= HEARTBEAT_SEND_INTERVAL_NS){
               protocol::HeartbeatMsg heatbeat{
                .header=protocol::make_header<protocol::HeartbeatMsg>(protocol::MSG_HEARTBEAT),
               };
               last_heartbeat_sent_=now;
               send_message(&heatbeat.header); 
            }

        }

        [[nodiscard]] SendFlushResult flush_send_buffer()noexcept{
            while(inline_send_offset_ < inline_send_size_){
                const auto* write_ptr=inline_send_buffer_.data() + inline_send_offset_; 
                const ssize_t pending_bytes=inline_send_size_ - inline_send_offset_;

                const ssize_t written=::send(socket_fd_,write_ptr,pending_bytes,0);

                if(written>0){
                    inline_send_offset_+=static_cast<std::size_t>(written);
                    continue;
                }

                if(written== -1 && (errno ==EAGAIN || errno==EWOULDBLOCK)){
                    return SendFlushResult::WOULD_BLOCK;
                }

                return SendFlushResult::SOCKET_ERROR;

            }

            inline_send_offset_=0;
            inline_send_size_=0;

            while(first_send_block_ != INVALID_SEND_BLOCK_INDEX){
                if(send_block_pool_ == nullptr)[[unlikely]]{
                    return SendFlushResult::SOCKET_ERROR;
                }

                SendBufferBlock& block= send_block_pool_->block(first_send_block_);
                while(block.offset < block.size){
                    const auto* write_ptr=block.bytes.data()+ block.offset;
                    std::size_t pending_bytes=block.size - block.offset;
                    
                    const ssize_t written=::send(socket_fd_,write_ptr,pending_bytes,0);

                    if(written>0){
                        block.offset=static_cast<std::uint16_t>(block.offset + static_cast<std::size_t>(written));
                        continue;
                    }

                    if(written== -1 && (errno ==EAGAIN || errno==EWOULDBLOCK))
                    {
                        return SendFlushResult::WOULD_BLOCK;
                    }

                    return SendFlushResult::SOCKET_ERROR;

                }

                release_front_sned_block();
            }

            return SendFlushResult::FLUSHED;
        }


        [[nodiscard]] int socket_fd() const noexcept { return socket_fd_; }

        [[nodiscard]] core::ParticipantId participant_id() const noexcept {
            return participant_id_;
        }

        [[nodiscard]] bool has_pending_write() const noexcept {
            return ((inline_send_size_ > inline_send_offset_) || (first_send_block_ != INVALID_SEND_BLOCK_INDEX));
        }

        [[nodiscard]] bool disconnect_requested() const noexcept {
            return disconnect_requested_;
        }
        



        private:
        static constexpr std::size_t RECV_BUFFER_CAPACITY=16'384;
        static constexpr std::size_t INLINE_SEND_BUFFER_CAPACITY=4'096;

        int socket_fd_{-1};
        SessionState state_{SessionState::CONNECTED};
        core::ParticipantId participant_id_{0};
        std::uint32_t recv_seq_{1};
        std::uint32_t send_seq_{1};
        std::array<std::uint8_t,RECV_BUFFER_CAPACITY>recv_buffer_{};
        std::array<std::uint8_t,INLINE_SEND_BUFFER_CAPACITY>inline_send_buffer_{};
        std::size_t recv_size_{0};
        std::size_t inline_send_size_{0};
        std::size_t inline_send_offset_{0};
        std::uint32_t first_send_block_{INVALID_SEND_BLOCK_INDEX};
        std::uint32_t last_send_block_{INVALID_SEND_BLOCK_INDEX};
        core::Timestamp last_heartbeat_recv_{0};
        core::Timestamp last_heartbeat_sent_{0};
        bool disconnect_requested_{false};
        InboundOrderQueue& inbound_queue_;
        core::ParticipantId* next_participant_id_{nullptr};
        core::LogicalClock* inbound_clock_{nullptr};
        SessionEventSink* event_sink_{nullptr};
        SessionAuthenticator* authenticator_{nullptr};
        SendBufferBlockPool* send_block_pool_{nullptr};
    };

}