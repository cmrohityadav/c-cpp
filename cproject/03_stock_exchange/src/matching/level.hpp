#pragma once

#include"matching/order.hpp"

namespace exchange::matching{
    struct alignas(64) Level{
        core::Price price{0};
        core::Quantity total_qty{0};
        std::uint32_t order_count{0};
        Order* head{nullptr};
        Order* tail{nullptr};

        void add_order(Order* order)noexcept{
            order->prev=tail;
            order->next=nullptr;
            order->parent_level=this;

            if(tail != nullptr){
                tail->next=order;
            }else{
                head=order;
            }

            tail=order;

            total_qty+=order->display_qty;

            ++order_count;

        }
    };
}