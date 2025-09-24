

#include "tcp_connect.h"
#include "byte_tools.h"

#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdexcept>
#include <cstring>
#include <iostream>
#include <chrono>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/poll.h>
#include <limits>
#include <utility>

const std::string &TcpConnect::GetIp() const {
    return ip_;
}

int TcpConnect::GetPort() const {
    return port_;
}

TcpConnect::TcpConnect(std::string ip, int port, std::chrono::milliseconds connectTimeout, std::chrono::milliseconds readTimeout):ip_(ip), port_(port), connectTimeout_(connectTimeout), readTimeout_(readTimeout)
{
    sock_=socket(AF_INET , SOCK_STREAM,  0);
}

TcpConnect::~TcpConnect(){
    close(sock_);
}

void TcpConnect::EstablishConnection()
{
    struct sockaddr_in sockad;
    struct timeval t;
    fd_set fds;
    int r;
    sockad.sin_family = AF_INET;
    sockad.sin_port = htons(port_);
    if (inet_pton(AF_INET, ip_.c_str(), &sockad.sin_addr) <= 0)
    {
       throw std::runtime_error("Invalid address");
    }
    int f = fcntl(sock_, F_GETFL, 0);
    if (f==-1) throw std::runtime_error("Changing flags error");
    f|=O_NONBLOCK;
    if (fcntl(sock_, F_SETFL, f)<0) throw std::runtime_error("Changing flags error");
    if (connect(sock_, (struct sockaddr *)&sockad, sizeof(sockad)) <0)
    {if (errno!=EAGAIN and errno!=EALREADY and errno!=EINPROGRESS)
        throw std::runtime_error("Unsuccessful connection");
    }
    t.tv_sec=0;
    t.tv_usec=connectTimeout_.count()*1000;
    FD_ZERO(&fds);
    FD_SET(sock_, &fds);
    r = select(sock_ + 1, NULL, &fds, NULL, &t);
    f = fcntl(sock_, F_GETFL, 0);
    if (f==-1) throw std::runtime_error("Changing flags error");
    f-=O_NONBLOCK;
    if (fcntl(sock_, F_SETFL, f)<0) throw std::runtime_error("Changing flags error");
    if (r==0 or r==-1)
        throw std::runtime_error("Timeout");
    socklen_t len = sizeof(r);
    if (getsockopt(sock_, SOL_SOCKET, SO_ERROR, &r, &len) == -1)
        throw std::runtime_error("Unsuccessful getsockopt()");
    if (r)
        throw std::runtime_error("Connection error");

}

void TcpConnect::SendData(const std::string& data) const
{
    if (send(sock_, (unsigned char*) data.c_str(), data.size(), 0) ==-1)
    {
        throw std::runtime_error("Unsuccessful sending");
    }
}

std::string TcpConnect::ReceiveData(size_t bufferSize) const
{
    int f = fcntl(sock_, F_GETFL, 0);
    if (f==-1) throw std::runtime_error("Changing flags error");
    f|=O_NONBLOCK;
    if (fcntl(sock_, F_SETFL, f)<0) throw std::runtime_error("Changing flags error");
    struct pollfd fd;
    fd.fd=sock_;
    fd.events=POLLIN;
    int poll_res = poll(&fd, sizeof(pollfd), readTimeout_.count());
    if (poll_res<0)
    {
        throw std::runtime_error("Poll error");
    }
    else if (poll_res==0)
    {
        throw std::runtime_error("Timeout exceeded");
    }
    f = fcntl(sock_, F_GETFL, 0);
    if (f==-1) throw std::runtime_error("Changing flags error");
    f-=O_NONBLOCK;
    if (fcntl(sock_, F_SETFL, f)<0) throw std::runtime_error("Changing flags error");
    if (bufferSize==0)
    {
        char size_[4];
        auto startfirst = std::chrono::steady_clock::now();
        auto sizeofstr = recv(sock_, size_, 4, 0);
        if (sizeofstr<4)
        {
            throw std::runtime_error("Receive error");
        }
        auto distancefirst = std::chrono::steady_clock::now()-startfirst;
        if (distancefirst.count()/1000000>readTimeout_.count()) throw std::runtime_error("Timeout exceeded");
        bufferSize = BytesToInt(size_);
        char s[bufferSize];
        char a[bufferSize];
        int pos = 0;
        auto start = std::chrono::steady_clock::now();
        auto left = bufferSize;
        while (left>0)
        {
            auto distance = std::chrono::steady_clock::now()-start;
            if (distance.count()/1000000>readTimeout_.count()) throw std::runtime_error("Timeout exceeded");
            int p = recv(sock_, s, left, 0);
            if (p==-1)
            {
                throw std::runtime_error("Receive error");
            }
            left-=p;
            for (int i=0; i<p; i++)
            {
                a[pos]=s[i];
                pos++;
            }
        }
        std::string reply(a, bufferSize);
        return reply;
    }
    else
    {
        char s[bufferSize];
        char a[bufferSize];
        int pos = 0;
        auto start = std::chrono::steady_clock::now();
        auto left = bufferSize;
        while (left>0)
        {
            auto distance = std::chrono::steady_clock::now()-start;
            if (distance.count()/1000000>readTimeout_.count()) throw std::runtime_error("Timeout exceeded");
            int p = recv(sock_, s, left, 0);
            if (p==-1)
            {
                throw std::runtime_error("Receive error");
            }
            left-=p;
            for (int i=0; i<p; i++)
            {
                a[pos]=s[i];
                pos++;
            }
        }
        std::string reply(a, bufferSize);
        return reply;
    }
}

void TcpConnect::CloseConnection()
{
    int i =shutdown(sock_, SHUT_RD);
}
