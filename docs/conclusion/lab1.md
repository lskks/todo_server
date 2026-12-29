## Q1. Socket 与 File Descriptor
Q: socket()、bind()、listen() 分别对内核中的 Socket 做了什么？

A: 
- `socket()` 创建内核中的 Socket 对象及相关状态，并在进程的文件描述符表中分配一个条目并返回其 fd
- `bind()` 为之前已经创建的 socket 分配一个本地地址(IP address + port)
- `listen()` 将socket转变为一个 passive socket

Q: 为什么一个 Socket 可以使用与普通文件相同的 read() 和 write() 接口？

A: Linux 通过 VFS 和文件描述符提供统一的 I/O 抽象

Q2. TCP Connection
Q: 为什么 accept() 要返回一个新的 FD？Listening Socket 和 Connected Socket 的区别是什么？

A: accept() 返回一个新的 FD 是为了创建一个新的连接，使得服务器可以同时处理多个客户端请求。Listening Socket 用于监听和接受新的连接请求，而 Connected Socket 用于与已建立连接的客户端进行通信。

除此之外. 每个 Connected Socket 都维护了独立的 TCP 状态，包括：
- 发送和接收缓冲区。
- Sequence Number 和 ACK。
- 流量控制与拥塞控制状态。
- 对端的 IP 地址与端口。

Q3. Listen Backlog
你的 LISTENQ = 1024 代表什么？

A: LISTENQ = 1024 表示服务器在 listen() 调用中指定的最大连接请求队列长度为 1024, 在linux中即complete queue的最大长度,与net.core.somaxconn取其最小值。当有新的连接请求到达时，如果当前队列已满，新的连接请求将被拒绝

如果服务器阻塞在第一个客户端的 read() 上，第二个客户端能否完成 TCP 三次握手？为什么？

A: 第二个客户端仍然可以完成 TCP 三次握手，因为三次握手是由内核处理的，与应用层的 read() 调用无关。只要服务器的 listen socket 处于监听状态，内核会接受新的连接请求并将其放入连接队列中，即使应用程序正在阻塞等待第一个客户端的数据


Q4. TCP Byte Stream
为什么不需要保证每次 read() 和客户端的 write() 一一对应？

A: TCP 是一个字节流协议，它不保证数据的边界。因此，read() 可能会读取到多个 write() 写入的数据，或者一个 write() 可能会被多次 read() 读取。这种特性使得应用程序不需要保证每次 read() 和 write() 一一对应

为什么需要实现 writen()，却没有实现 readn()？

A: writen() 的实现是为了确保将指定数量的字节写入到 socket 中，因为 write() 可能会因为缓冲区满而写入不完整的数据。而 read() 不需要实现 readn()，因为应用程序通常可以根据实际需求来处理读取到的数据，而不需要保证读取到指定数量的字节

Q5. Error Handling
以下四种情况分别应该如何处理？为什么？
- read() 返回 0。
- read() 返回 -1，errno == EINTR。
- send() 返回 -1，errno == EPIPE。
- bind() 返回 -1，errno == EADDRINUSE。

A:
- read() 返回 0：表示对端已经关闭连接，应该关闭当前 socket 并释放相关资源。
- read() 返回 -1，errno == EINTR：表示 read() 调用被信号中断，可以选择重新调用 read()，继续读取数据。
- send() 返回 -1，errno == EPIPE：表示对端已经关闭连接，发送数据失败，应该关闭当前 socket 并释放相关资源。
- bind() 返回 -1，errno == EADDRINUSE：表示指定的地址已经被占用，应该选择一个不同的端口号或者等待一段时间后重试绑定操作。


Q6. Resource Management
当前代码中有哪些地方需要手动管理 FD 的生命周期？

在当前代码中，需要手动管理 FD 的生命周期的地方包括：
- 在 accept() 返回新的 FD 后，需要确保在适当的时候关闭这个 FD。
- 在处理完一个客户端的请求后，需要关闭与该客户端关联的 FD。
- 在发生错误或异常时，需要确保所有相关的 FD 都被正确关闭。

如果发生异常，怎样才能确保一个 FD 恰好被关闭一次？

使用 RAII 可以做到

Q7. Server Architecture
假设现在需要同时服务 1000 个客户端，当前架构最大的瓶颈是什么？你能想到哪些解决方案？

阻塞式的单线程架构是当前最大的瓶颈，因为它只能同时处理一个客户端的请求，其他客户端必须等待。解决方案包括：
- 使用多线程或多进程架构，每个客户端连接由一个独立的线程或进程处理，从而实现并发处理。
- 使用非阻塞 I/O 和事件驱动模型（如 epoll 或 select），允许单个线程同时处理多个客户端连接