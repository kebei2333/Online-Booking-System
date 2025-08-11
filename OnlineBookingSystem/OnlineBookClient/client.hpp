#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <string>
#include <iostream>
#include <jsoncpp/json/json.h>

using namespace std;
const int OFFSET = 2;

enum OP_TYPE
{
    LOGIN = 1,
    REGISTER,
    CHECK,
    BOOK,
    CHECK_OWN,
    CANCEL,
    QUIT
};

class socket_client
{
public:
    socket_client()
    {
        sockfd = -1;
        ips = "127.0.0.1";
        port = 6000;
        login_flag = false;
        usr_option = 0;
        running = true;
    }

    socket_client(string ips, short port)
    {
        sockfd = -1;
        this->ips = ips;
        this->port = port;
        login_flag = false;
        usr_option = 0;
        running = true;
    }

    ~socket_client()
    {
        close(sockfd);
    }

    void PirntInfo();
    bool Connect_server();
    void Run();
    void User_Register();
    void User_Login();
    void User_Show_Information();
    void User_Subscribe_Ticket();
    void User_Show_Sub_Ticket();
    void User_Cancel_Sub_Ticket();

private:
    string ips;
    short port;
    int sockfd;

    bool login_flag; // 登录标志

    string usrname;
    string usrnumber;

    int usr_option;
    bool running;

    Json::Value m_val;
};