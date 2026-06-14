#include <iostream>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/epoll.h>
#include <fcntl.h>
#include <cstdio>
using namespace std;
#define MAX_EVENTS 1024
#define BUF_RECV 4096
#define FILE_BUF 65536
static int set_nonblocking(int fd)
{
    int flag = fcntl(fd, F_GETFL, 0);
    if (flag == -1)
        return -1;
    return fcntl(fd, F_SETFL, flag | O_NONBLOCK);
}
void parseHttpRequest(const char* reqBuf, char* path)
{
    memset(path, 0, 256);
    sscanf(reqBuf, "GET %s HTTP/1.1", path);
}


int readStaticFile(const char* filePath, char* fileBuf)
{
    FILE* fp = fopen(filePath, "r");
    if (fp == nullptr)
    {
        return -1;
    }
    size_t len = fread(fileBuf, 1, FILE_BUF - 1, fp);
    fileBuf[len] = '\0';
    fclose(fp);
    return 0;
}

int main()
{
 
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1)
    {
        perror("socket 创建失败");
        exit(EXIT_FAILURE);
    }
    cout << "socket 创建成功，fd = " << server_fd << endl;


    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt)) == -1)
    {
        perror("setsockopt 失败");
        exit(EXIT_FAILURE);
    }


    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(8080);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) == -1)
    {
        perror("bind 绑定失败");
        exit(EXIT_FAILURE);
    }
    cout << "绑定 8080 端口成功" << endl;


    if (listen(server_fd, 5) == -1)
    {
        perror("listen 失败");
        exit(EXIT_FAILURE);
    }
    cout << "服务器开始监听 8080 端口..." << endl;

    if (set_nonblocking(server_fd) < 0)
    {
        perror("set_nonblock listen_fd fail");
        exit(EXIT_FAILURE);
    }


    int epoll_fd = epoll_create1(0);
    if (epoll_fd == -1)
    {
        perror("epoll_create1 创建失败");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    struct epoll_event ev;
 
    ev.data.fd = server_fd;
    ev.events = EPOLLIN | EPOLLET;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &ev) == -1)
    {
        perror("epoll_ctl 添加server_fd失败");
        close(epoll_fd);
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    struct epoll_event events[MAX_EVENTS];
    cout << "epoll(ET非阻塞) 初始化完成，进入事件循环等待客户端连接..." << endl;


    while (true)
    {
        int n_ready = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);
        if (n_ready <= 0)
            continue;

        for (int i = 0; i < n_ready; ++i)
        {
            int fd = events[i].data.fd;

          
            if (fd == server_fd)
            {
         
                while (true)
                {
                    struct sockaddr_in client_addr;
                    socklen_t client_len = sizeof(client_addr);
                    int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
                    if (client_fd == -1)
                    {
                  
                        if (errno == EAGAIN || errno == EWOULDBLOCK)
                            break;
                        perror("accept 失败");
                        continue;
                    }
                    cout << "新客户端连接成功！client_fd = " << client_fd << endl;

               
                    set_nonblocking(client_fd);

                 
                    ev.data.fd = client_fd;
                    ev.events = EPOLLIN | EPOLLET;
                    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &ev);
                }
            }
          
            else if (events[i].events & EPOLLIN)
            {
                char recvBuf[BUF_RECV] = {0};
                int totalRead = 0;
            
                while (true)
                {
                    ssize_t nRecv = recv(fd, recvBuf + totalRead, BUF_RECV - totalRead - 1, 0);
                    if (nRecv > 0)
                    {
                        totalRead += nRecv;
                    }
                    else if (nRecv == 0)
                    {
                        
                        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, nullptr);
                        close(fd);
                        cout << "客户端正常断开，fd=" << fd << "\n" << endl;
                        goto close_conn;
                    }
                    else
                    {
                  
                        if (errno == EAGAIN || errno == EWOULDBLOCK)
                            break;
                      
                        perror("recv error");
                        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, nullptr);
                        close(fd);
                        goto close_conn;
                    }
                }
                char path[256] = {0};
                parseHttpRequest(recvBuf, path);
                cout << "收到请求路径：" << path << endl;
                char filePath[256] = "index.html";
                if (strcmp(path, "/") != 0)
                {
                    snprintf(filePath, sizeof(filePath), "%s", path + 1);
                }

                char fileBuf[FILE_BUF] = {0};
                if (readStaticFile(filePath, fileBuf) == 0)
                {
                    char header[512] = {0};
                    snprintf(header, sizeof(header),
                             "HTTP/1.1 200 OK\r\nContent-Type: text/html;charset=utf-8\r\nContent-Length:%zu\r\n\r\n",
                             strlen(fileBuf));
                    send(fd, header, strlen(header), 0);
                    send(fd, fileBuf, strlen(fileBuf), 0);
                }
                else
                {
                    const char* resp404 = "HTTP/1.1 404 Not Found\r\nContent-Type:text/html;charset=utf-8\r\n\r\n<h1>404 Not Found</h1>";
                    send(fd, resp404, strlen(resp404), 0);
                }
                epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, nullptr);
                close(fd);
                cout << "本次请求处理完毕，关闭fd=" << fd << "\n" << endl;
close_conn:;
            }
        }
    }

    close(epoll_fd);
    close(server_fd);
    cout << "服务器关闭" << endl;
    return 0;
}