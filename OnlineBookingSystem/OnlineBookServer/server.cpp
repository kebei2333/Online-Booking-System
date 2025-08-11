#include "server.hpp"

// mysqlclient
bool mysql_client::mysql_ConnectServer()
{
    mysql_con = mysql_init(NULL);
    if (mysql_con == NULL)
    {
        std::cerr << "mysql_init failed" << std::endl;
        return false;
    }

    if(!mysql_real_connect(mysql_con, db_ips.c_str(), db_usrname.c_str(), db_passwd.c_str(), db_dbname.c_str(), 3306, NULL, 0))
    {
        std::cerr << "connect db server error! Error: " << mysql_error(mysql_con) << std::endl;
        cout << "connect db server error!" << endl;
        mysql_con = nullptr;
        return false;
    }
    return true;
}
bool mysql_client::mysql_Register(const string &number, const string &passwd, const string &usrname)
{
    //"insert into user_info values(0,"13200000000",'小王','123456'1);
    string sql = string("insert into user_info values(0,'")+number+string("','")+usrname+string("','")+passwd+string("',1)");
    //调试信息
    std::cout << "Executing SQL: " << sql << std::endl;

    if (mysql_query(mysql_con, sql.c_str()) != 0)
    {
        cout << "sql语句执行失败！" << endl;
        return false;
    }
    return true;
}

bool mysql_client::mysql_Login(const string &number, const string &passwd, string &usrname)
{
    //select username,passwd from user_info where tel=13300000000;
    string sql1 = string("select username,passwd from user_info where tel=")+number;
    if (mysql_query(mysql_con, sql1.c_str()) != 0)
    {
        cout << "sql语句执行失败！" << endl;
        return false;
    }

    MYSQL_RES *r = mysql_store_result(mysql_con);
    if (r == NULL)
    {
        return false;
    }

    //获取结果集有多少行，0行代表未查询到，意味着用户未注册
    int num = mysql_num_rows(r);
    if (num == 0)
    {
        mysql_free_result(r);
        return false;
    }

    MYSQL_ROW row = mysql_fetch_row(r);
    usrname = row[0];
    string password = row[1];

    if (password.compare(passwd) != 0)
    {
        cout << "密码不一致!" << endl;
        return false;
    }
    mysql_free_result(r);

    return true;
}

bool mysql_client::mysql_Show_Information(Json::Value &resval)
{
    string sql2 = "select tk_id,addr,max,num,use_date from ticket_info";
    if (mysql_query(mysql_con, sql2.c_str()) != 0)
    {
        cout << "sql语句执行失败！" << endl;
        return false;
    }

    //处理结果集
    MYSQL_RES *r = mysql_store_result(mysql_con);
    if (r == NULL)
    {
        return false;
    }

    //获取结果集有多少行，0行代表未查询到
    int num = mysql_num_rows(r);
    if (num == 0)
    {
        resval["status"] = "OK";
        resval["num"] = 0;
        return false;
    }

    resval["status"] = "OK";
    resval["num"] = num;

    for (int i = 0; i < num; i++)
    {
        MYSQL_ROW row = mysql_fetch_row(r);
        Json::Value tmp;
        tmp["tk_id"] = row[0];
        tmp["add"] = row[1];
        tmp["max"] = row[2];
        tmp["num"] = row[3];
        tmp["use_date"] = row[4];
        resval["arr"].append(tmp);
    }
    return true;

}

bool mysql_client::mysql_user_begin()
{
    if (mysql_query(mysql_con, "begin") != 0)
    {
        return false;
    }
    return true;
}

bool mysql_client::mysql_user_commit()
{   
    if (mysql_query(mysql_con, "commit") != 0)
    {
        return false;
    }
    return true;
}

bool mysql_client::mysql_user_rollback()
{
    if (mysql_query(mysql_con, "rollback") != 0)
    {
        return false;
    }
    return true;
}

bool mysql_client::mysql_Subscribe_Ticket(int tk_id, string tel)
{
    mysql_user_begin();
    string s1 = string("select max,num from ticket_info where tk_id=") + to_string(tk_id);
    if (mysql_query(mysql_con, s1.c_str()) != 0)
    {
        cout << "查询max，num失败！" << endl;
        mysql_user_rollback();
        return false;
    }

    MYSQL_RES * r = mysql_store_result(mysql_con);
    if (r == NULL)
    {
        cout << "获取结果集失败！" << endl;
        mysql_user_rollback();
        return false;
    }
    int Num = mysql_num_rows(r);
    if (Num != 1)
    {
        cout << "记录行不唯一！" << endl;
        mysql_user_rollback();
        return false;
    }

    MYSQL_ROW row = mysql_fetch_row(r);
    string str_max = row[0];    //总票数
    string str_num = row[1];    //已定票数
    int tk_max = atoi(str_max.c_str());
    int tk_num = atoi(str_num.c_str());
    if (tk_max <= tk_num)
    {
        cout << "there is no tikets aviliable!" << endl;
        mysql_user_rollback();
        return false;
    }

    tk_num++;
    //update ticket_info set num=3 where tk_id=1;
    string s2 = string("update ticket_info set num=") + to_string(tk_num) + string(" where tk_id=") + to_string(tk_id);
    if (mysql_query(mysql_con, s2.c_str()) != 0)    
    {
        cout << "update ticket_info failed!" << endl;
        mysql_user_rollback();
        return false;
    }
    
    //sub ticket;
    //insert into sub_ticket values(0,1,'13500000000',now())
    string s3 = string("insert into sub_ticket values(0,") + to_string(tk_id) + string(",'") + tel + string("',now())");
    if (mysql_query(mysql_con, s3.c_str()) != 0)
    {
        cout << "insert ticket_info failed!" << endl;
        mysql_user_rollback();
        return false;
    }

    mysql_user_commit();
    return true;

}

bool mysql_client::mysql_User_Show_Sub_Ticket(Json::Value &resval, string tel)
{
    string s4 = string("select yd_id,ticket_info.tk_id, addr,use_date from ticket_info,sub_ticket where sub_ticket.tel=") + tel + string(" and sub_ticket.tk_id = ticket_info.tk_id");
    if (mysql_query(mysql_con, s4.c_str()) != 0)
    {
        cout << "check your ticket_info failed!" << endl;
        mysql_user_rollback();
        return false;
    }

    //处理结果集
    MYSQL_RES *r = mysql_store_result(mysql_con);
    if (r == NULL)
    {
        return false;
    }

    //获取结果集有多少行，0行代表未查询到
    int n = mysql_num_rows(r);
    if (r == 0)
    {
        cout << "未查询到结果集！" << endl;
        resval["status"] == "OK";
        resval["num"] == 0;
        return false;
    }

    resval["status"] == "OK";
    resval["num"] == n;

    for (int i = 0; i < n; i++);
    {
        MYSQL_ROW row = mysql_fetch_row(r);
        Json::Value tmp;
        tmp["yd_id"] = row[0];
        tmp["tk_id"] = row[1];
        tmp["addr"] = row[2];
        tmp["use_date"] = row[3];
        //json数组
        resval["arr"].append(tmp);
    }
    return true;

}

bool mysql_client::mysql_User_Cancel_Sub_Ticket(int tk_id, string tel)
{

}

// socket_listen
bool socket_listen::socket_init()
{
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd == -1)
    {
        return false;
        // perror("socket");
    }

    // bind
    struct sockaddr_in saddr;
    memset(&saddr, 0, sizeof(saddr));
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(m_port);
    saddr.sin_addr.s_addr = inet_addr(m_ips.c_str()); // 转为字符串

    int res = bind(sockfd, (struct sockaddr *)&saddr, sizeof(saddr));
    if (-1 == res)
    {
        cout << "bind error." << endl;
        close(sockfd);
        return false;
    }

    // 监听listen
    res = listen(sockfd, LIS_MAX);
    if (-1 == res)
    {
        return false;
    }

    return true;
}

int socket_listen::accept_client()
{
    int c = accept(sockfd, NULL, NULL);
    return c;
}
void socket_con::Send_Error()
{
    Json::Value res_val;
    res_val["status"] = "ERR";
    send(c, res_val.toStyledString().c_str(), strlen(res_val.toStyledString().c_str()), 0);
}

void socket_con::Send_Ok()
{
    Json::Value res_val;
    res_val["status"] = "OK";
    send(c, res_val.toStyledString().c_str(), strlen(res_val.toStyledString().c_str()), 0);
}

void socket_con::User_Register()
{
    // 提取信息
    string usrnumber, passwd, usrname;
    usrnumber = val["usr_number"].asString();
    passwd = val["usr_password"].asString();
    usrname = val["usr_name"].asString();

    if (usrnumber.empty() || passwd.empty() || usrname.empty())
    {
        Send_Error();
    }

    mysql_client cli;
    if (!cli.mysql_ConnectServer())
    {
        //调试信息
        std::cerr << "Failed to connect to database." << std::endl;

        Send_Error();
        return;
    }

    if (!cli.mysql_Register(usrnumber, passwd, usrname))
    {
        //调试信息
        std::cerr << "Failed to register user." << std::endl;

        Send_Error();
        return;
    }
    Send_Ok();
    return;
}

void socket_con::User_Login()
{
    //提取信息
    string tel = val["usr_number"].asString();
    string passwd = val["usr_passwd"].asString();
    string usr_name;

    mysql_client cli;
    if (!cli.mysql_ConnectServer())
    {
        Send_Error();
    }

    if (!cli.mysql_Login(tel, passwd, usr_name))
    {
        Send_Error();
    }

    Json::Value res_val;
    res_val["status"] = "OK";
    res_val["usr_name"] = usr_name;
    send(c, res_val.toStyledString().c_str(), strlen(res_val.toStyledString().c_str()), 0);
}

void socket_con::User_Show_Information()
{   
    Json::Value resval;
    mysql_client cli;
    if (!cli.mysql_ConnectServer())
    {
        Send_Error();
        return ;
    }

    if (!cli.mysql_Show_Information(resval))
    {
        Send_Error();
        return ;
    }

    send(c, resval.toStyledString().c_str(), strlen(resval.toStyledString().c_str()), 0);
    return ;
}

void socket_con::User_Subscribe_Ticket()
{
    //client ->tk_id, tel
    int tk_id = val["index"].asInt();
    string tel = val["usrnumber"].asString();

    mysql_client cli;
    if (!cli.mysql_ConnectServer())
    {
        cout << "Connect to server error!" << endl;
        Send_Error();
        return ;
    }

    if (!cli.mysql_Subscribe_Ticket(tk_id, tel))
    {
        Send_Error();
        return ;
    }

    Send_Ok();
    return ;
}

void socket_con::User_Show_Sub_Ticket()
{
    Json::Value resval;
    string tel = val["usrnumber"].asString();
    mysql_client cli;
    if (!cli.mysql_ConnectServer())
    {
        Send_Error();
        return ;
    }

    if (!cli.mysql_User_Show_Sub_Ticket(resval, tel))
    {
        Send_Error();
        return ;
    }

    send(c, resval.toStyledString().c_str(), strlen(resval.toStyledString().c_str()), 0);
    return ;

}

void socket_con::User_Cancel_Sub_Ticket()
{

}

void socket_con::Recv_data()
{
    char buff[256] = {0};
    int n = recv(c, buff, 255, 0);
    if (n <= 0)
    {
        cout << "client is closed." << endl;
        delete this;
        return;
    }

    // 测试
    cout << "recv:" << buff << endl;
    Json::Reader Read;
    if (!Read.parse(buff, val))
    {
        cout << "Recv_data:解析json失败" << endl;
        Send_Error();
        return;
    }

    int ops = val["type"].asInt();
    // LOGIN = 1, REGISTER,  CHECK, BOOK, CHECK_OWN, CANCEL,QUIT
    switch (ops)
    {
    case LOGIN:
        User_Login();
        break;
    case REGISTER:
        User_Register();
        break;
    case CHECK:
        User_Show_Information();
        break;
    case BOOK:
        User_Subscribe_Ticket();
        break;
    case CHECK_OWN:
        User_Show_Sub_Ticket();
        break;
    case CANCEL:
        User_Cancel_Sub_Ticket();
        break;

    default:
        cout << "输入无效!" << endl;
        break;
    }

    /*
    cout <<"recv" << buff << endl;
    Json::Value val;
    val["status"] = "OK";
    send(c, val.toStyledString().c_str(), strlen(val.toStyledString().c_str()), 0);
    //send(c, "ok", 2, 0);
   */
}

void SOCK_CON_CALLBACK(int fd, short ev, void *arg)
{
    socket_con *p = (socket_con *)arg;

    if (ev & EV_READ)
    {
        p->Recv_data();
    }
}
void SOCK_LIS_CALLBACK(int sockfd, short ev, void *arg)
{
    socket_listen *p = (socket_listen *)arg;
    if (p == NULL)
    {
        return;
    }

    if (ev & EV_READ)
    {
        // 处理读事件
        int c = p->accept_client();
        if (c == -1)
        {
            return;
        }

        cout << "accept:c=" << c << endl;

        socket_con *q = new socket_con(c);

        struct event *c_ev = event_new(p->Get_base(), c, EV_READ | EV_PERSIST, SOCK_CON_CALLBACK, q);
        if (c_ev == NULL)
        {
            close(c);
            delete q;
            return;
        }
        q->Set_ev(c_ev);
        // 添加到libevent
        event_add(c_ev, NULL);
    }
}

int main()
{
    // 监听套接字
    socket_listen sock_ser;
    if (!sock_ser.socket_init())
    {
        cout << "socket init error." << endl;
        exit(1);
    }

    // 创建libevent base
    struct event_base *base = event_init();
    if (base == NULL)
    {
        cout << "base NULL." << endl;
    }

    // 设置socket_listen中的base
    sock_ser.Set_base(base);

    // 添加sockfd到libevent
    struct event *sock_ev = event_new(base, sock_ser.Get_sockfd(), EV_READ | EV_PERSIST, SOCK_LIS_CALLBACK, &sock_ser);
    event_add(sock_ev, NULL);

    // 启动事件循环
    event_base_dispatch(base); // select, epoll, poll

    event_free(sock_ev);
    event_base_free(base);
    // 释放资源

    return 0;
}
