#include <iostream>
#include <string.h>
#include <string>
#include <unistd.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <event.h>
#include <event2/event.h>
#include <jsoncpp/json/json.h>
#include <mysql/mysql.h>

using namespace std;

const int LIS_MAX = 10;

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

class mysql_client
{
public:
    mysql_client()
    {
        db_ips = "127.0.0.1";
        db_usrname = "root";
        db_dbname = "Project_Appointment";
        db_passwd = "233845";
        mysql_con = nullptr;
    }

    ~mysql_client()
    {
        if (mysql_con = nullptr)
            mysql_close(mysql_con);
    }

    bool mysql_ConnectServer();
    bool mysql_Register(const string &number, const string &passwd, const string &usrname);
    bool mysql_Login(const string &number, const string &passwd, string &usrname);
    bool mysql_Show_Information(Json::Value &resval);
    bool mysql_Subscribe_Ticket(int tk_id, string tel);
    bool mysql_User_Show_Sub_Ticket(Json::Value &resval, string tel);
    bool mysql_User_Cancel_Sub_Ticket(int tk_id, string tel);

private:
    bool mysql_user_begin();
    bool mysql_user_commit();
    bool mysql_user_rollback();

private:
    MYSQL * mysql_con;
    string db_ips;
    string db_usrname;
    string db_dbname;
    string db_passwd;
};

// 链接方法封装到类里
class socket_listen
{
public:
    socket_listen()
    {
        sockfd = -1;
        m_port = 6000;
        m_ips = "127.0.0.1";
    }
    socket_listen(string ips, short port) : m_ips(ips), m_port(port)
    {
        sockfd = -1;
    }
    bool socket_init();
    int accept_client();

    void Set_base(struct event_base *base)
    {
        this->base = base;
    }

    int Get_sockfd() const
    {
        return sockfd;
    }

    struct event_base *Get_base() const
    {
        return base;
    }

private:
    int sockfd;
    short m_port;
    string m_ips;
    struct event_base *base;
};

class socket_con
{
public:
    socket_con(int fd) : c(fd)
    {
        c_ev = NULL;
    }

    void Set_ev(struct event *ev)
    {
        c_ev = ev;
    }

    ~socket_con()
    {
        event_free(c_ev);
        close(c);
    }

    void Recv_data();
    void Send_Error();
    void Send_Ok();

    //功能函数
    void User_Register();
    void User_Login();
    void User_Show_Information();
    void User_Subscribe_Ticket();
    void User_Show_Sub_Ticket();
    void User_Cancel_Sub_Ticket();

private:
    int c;
    struct event *c_ev;

    Json::Value val;
};
