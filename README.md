#SLY-epoll-http-server
基于 Linux C++ 原生 Socket + epoll IO 多路复用（ET 边缘触发 + 非阻塞 IO）实现的高并发 HTTP 静态 Web 服务器

##技术栈
-编程语言：C++
-运行系统：Linux（Ubuntu / CentOS / WSL）
-核心系统调用：socket、bind、listen、accept、epoll、fcntl、send、recv
-并发模型：epoll ET 边缘触发 + 非阻塞 IO
-应用协议：HTTP/1.1，仅解析 GET 请求、静态资源分发

##功能特性
-网络基础能力:TCP 服务端端口监听，配置端口复用解决服务频繁重启端口占用问题，绑定 0.0.0.0 支持本机任意网卡、局域网其他机器访问。
-高并发 IO 多路复用:单线程 epoll 模型，可同时维护大量客户端连接；无就绪事件时 epoll_wait 阻塞休眠，CPU 占用极低。
-非阻塞 IO + ET 边缘触发优化:所有文件描述符统一设置非阻塞；ET 模式下循环 accept、recv 一次性读完内核缓冲区全部数据，避免事件丢失、请求截断。
-原生 HTTP 协议解析:手动解析 HTTP GET 请求行，提取访问路径，自动映射本地静态 HTML 文件。
-自动状态码分发:静态文件存在：返回 200 OK，正常渲染网页；
-文件不存在：返回 404 Not Found 错误页面。
-连接资源自动回收:短连接设计，单次请求处理完毕后，先从 epoll 移除客户端 fd，再关闭套接字，杜绝文件描述符泄漏。
标准 HTTP 响应封装:自动拼接完整响应头、配置 Content-Type、携带 Content-Length，浏览器可正常解析并渲染 HTML 页面。

##项目目录结构
plaintext
epoll-http-server/
├── http_server.cpp    
├── index.html        
└── README.md          
##编译 & 运行
-1. 编译源码
bash
运行
g++ http_server.cpp -o http_server
-2. 启动服务端程序
bash
运行
./http_server
服务默认监听地址：0.0.0.0:8080
-3. 浏览器访问测试
正常访问首页
plaintext
http://127.0.0.1:8080
404 异常测试（访问不存在资源）
plaintext
http://127.0.0.1:8080/test.html

##整体执行流程
-创建监听 socket，配置端口复用，绑定 0.0.0.0:8080 并开启端口监听；
-创建 epoll 实例，监听 fd 设置非阻塞 + ET 边缘触发，注册进 epoll 内核事件表；
-进入 epoll_wait 事件循环，阻塞等待就绪 IO 事件；
-监听 fd 触发可读事件：循环 accept 批量取出全连接队列中新客户端连接，客户端 fd 设置非阻塞并注册进 epoll；
-客户端 fd 触发可读事件：循环非阻塞 recv 读取完整 HTTP 请求报文，解析请求访问路径；
-根据路径读取本地 HTML 静态文件，组装标准 HTTP 响应报文发送给浏览器；
-短连接请求处理完毕，从 epoll 移除客户端 fd、关闭套接字，继续等待下一轮客户端连接。

##注意事项
-epoll 是 Linux 平台专属系统调用，Windows 无法编译运行，推荐 WSL、Linux 虚拟机或云服务器部署；
-index.html 静态文件必须和编译出的可执行程序放在同一目录，否则会触发 404；
-当前仅支持 HTTP GET 请求、静态页面访问，未实现 POST 请求、长连接 Keep-Alive、多进程 / 多线程 Worker 等扩展能力，可基于本项目继续二次开发。

##适用场景
-Linux C++ 网络编程入门实战练手项目；
-后端面试讲解 Socket、epoll IO 多路复用、HTTP 底层原理演示 Demo；
-深入理解 Web 服务器底层网络模型、静态资源服务实现原理学习案例。
-添加markdown语法
