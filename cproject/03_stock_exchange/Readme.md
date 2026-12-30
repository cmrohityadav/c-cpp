## Build command
```bash
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -S . -B build

ninja -C build
```
## Terms
### BID
- highest price someone is willing to **BUY** at
- sabse jyda boli/kharidne wala, paise dene ko ready hai
### ASK
- lowest price someone is willing to **SELL** at
-  sabse sasta bechne ko ready hai

### SPREAD
- ask - bid = spread

### Depth
                ORDER BOOK DEPTH

        BUY (BIDS)          SELL (ASKS)
        ───────────          ───────────
        Price  Qty           Price  Qty
        ₹100   500           ₹101   200
        ₹99    300           ₹102   400
        ₹98    700           ₹103   600
        ₹97    900           ₹104   800


### Order Type
#### Limit
#### Market
- Buy/Sell immediately at the best available price
#### IOC
- Immediate OR Cancel Order
- Fill now, cancel Leftover
- It fills what it CAN Insatantly
#### FOK
- Fill Or Kill
- It must fill 100% instantly
- All now ,or Nothing
#### GTC
- Good Till Cancelled
- Stay Open,Till Filled or Cancelled

#### STOP 
- STOP LOSS
- 
#### STOP LIMIT

#### ICEBERG
- Show Tip,Hide Bulk
#### POST_ONLY
- Agar order immediately match ho jayega, exchange usse cancel/reject kar sakta hai, depending on exchange rules

## Memory Pool
- O(1) allocation
- O(1) deallocation
- no call to malloc or free
- cache aligned return
### Intrusive List vs Non-Intrusive List
- Intrusive list me list ka next/prev pointer actual object ke andar hota hai.
- head -> [slot 0,next] ->[slot 1,next] ->[slot 3,next] ->NULL
- Non-intrusive list me list object ke bahar ek separate node hota hai jo object ko point karta hai
```txt
- head -> [next] ->[next] ->[next] ->NULL
           |           |        |
         slot1     slot2     slot3

```
- index %n => index & (N-1)
# TODO
- study malloc and internal working of new keyword
- virtual memory
- when heap full for a program thenn How it call OS , when OS retirn virtual occurs page fault 
- understand cache line
- cache aligned return


## SPSC Queue

```txt
Thread 1 | TCP Gateway
Thread 2 | Risk Gateway
Thread 3 | Sequencer
Thread 4 | Matching
Thread 5 | Market Data
Thread 6 | Heatbeat
```
- we need Queue where producer and consumer never block each other, never call into the kernal and never touch the heap
- Each of the threads to work parallely
- Ring Buffer
- push() ->  Tail advance on push
- pop() ->  head will advance

# TODO
- 2^k , every multiple has its lowest k bits eqqual to 0;
- so remainder is exactly those k bits
- eg. number%n= number&(n-1)

- false sharing cache align between two core coherence at hardware level
- There we split into two cache align/lines
- Atomic | release |acquire |CAS

## Clocks
### Logical Time
- steady_clock -> Monotonic time measurement
- used by: sequencer,matching engine
### Real Time
- system_clock	Actual wall-clock time (date/time)
- used by: TCP gateway heartbeat supervisor,Journal flush policy

# TODO
- learn chrono lib

## Order

### Iceberg Oder

```txt
Buy 10k share at 150.25, peak 500

qty=10000 => 9500

display_qty=500 -> 500
hidden_qty=9500 -> 9000
peak_qty=500

500 share @ 150.25
Match ! 500 shares trade

- reduce qty by 500
- reduce display_qty by 500
- sees display_qty==0 ?

        - pull =min(hidden_qty,peak_qty)=min(9500,500)=500


```

# TODo
- learn trigger order, stop loss all
- triviliary copy
- std::span

## PMR 
- Polymorphic Memory Resource
- Monotonic Buffer Resource


# TODO
- explicit keyword
- std::pmr

## Order book

# Revise
- map | greater | less | RBT
- unordermap | HASHTable 
- multimap | RBT


## Memory
- bit   -> 0 or 1
- byte  -> 8 bits

### decimal number
- It having base 10

### hexadecimal
- it having base 16
- 0 to 9 and A to F
```txt
0x29=2*16+9*1 = 2*16^1 + 9*16^0
    
```

## NETWORKING
- IP Address -> 127.0.0.1 (localhost)
- PORT       -> 0 to 65535

### TCP
- Nothing is lost
- Nothing is duplicated
- Everything arrive in order

### Protocol aggreement
1. what does this message end?
2. what kind of messsage  is it?
3. what is it about and what is it replying to?

### FIX Protocol
- Financial Information Exchange


## FD file descriptor
 
## vtable
fn addresses per class <- obj

## EAGAIN and EWOULDBLOCK
## EPIPE

### inline send buffer

```text
+------------------+--------------------------+------------+
|   already sent   |    waiting to be sent    |    free    |
+------------------+--------------------------+------------+
0        inline_send_offset_       inline_send_size_     4096

```
### inline  Rec buffer
```text
                        5                      10
+-----------------------+-----------------------+
|    unparsed bytes     |                       |
+-----------------------+-----------------------+
0       offset      recv_size
```

## Event Loop
```text
forever:
1. ask the OS which socket are ready
2. handle each ready socket: accept,read or write....never wait
3. Go back tp 1
```

### kqueue 
- MAC
1. Register
2. wait
                      watchlist(kqueue)
- register fd 5       fd 5: Read
- register fd 6       fd 6: Read
- register fd 7       fd 7: Read
- wait......
-  bytes land in fd 7
- fd is readable

### epoll
- Linux

### io_uring
- Linux

### IO completion Ports(IOCP)
- Linux























