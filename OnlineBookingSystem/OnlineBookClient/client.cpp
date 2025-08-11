#include "client.hpp"

bool socket_client::Connect_server()
{
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (-1 == sockfd)
    {
        cout << "create sockfd error." << endl;
        return false;
    }

    struct sockaddr_in saddr;
    memset(&saddr, 0, sizeof(saddr));
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(port);
    saddr.sin_addr.s_addr = inet_addr(ips.c_str());

    int res = connect(sockfd, (struct sockaddr *)&saddr, sizeof(saddr));
    if (res == -1)
    {
        cout << "connect server error." << endl;
        return false;
    }
    cout << "connect server success." << endl;
    return true;
}

void socket_client::PirntInfo()
{
    if (login_flag)
    {
        cout << "---------已登录---用户名:" << usrname << "---------" << endl;
        cout << "---1.查看预约 2.预定 3.查看我的预约 4.取消预约 5.退出---" << endl;
        cout << "-----------------------------------------------------" << endl;
        cout << "请输入选项编号：" << endl;
        cin >> usr_option;
        usr_option += OFFSET;
    }
    else
    {
        cout << "-----未登录------游客-----" << endl;
        cout << "---1.登录 2.注册 3.退出---" << endl;
        cout << "-------------------------" << endl;
        cout << "请输入选项编号：" << endl;
        cin >> usr_option;
        if (usr_option == 3)
        {
            usr_option == QUIT;
        }
    }
}

void socket_client::User_Register()
{
    cout << "Please input your phone number." << endl;
    cin >> usrnumber;
    cout << "please input your name." << endl;
    cin >> usrname;

    string passwd;
    string tmp;
    cout << "please input your password." << endl;
    cin >> passwd;
    cout << "please input your password again." << endl;
    cin >> tmp;

    if (usrnumber.empty() || usrname.empty())
    {
        cout << "your name and number can not be empty!" << endl;
        return;
    }

    if (passwd.compare(tmp) != 0)
    {
        cout << "password is different!" << endl;
        return;
    }

    Json::Value val;
    val["type"] = REGISTER;
    val["usr_number"] = usrnumber;
    val["usr_name"] = usrname;
    val["usr_password"] = passwd;

    send(sockfd, val.toStyledString().c_str(), strlen(val.toStyledString().c_str()), 0);

    char buff[256] = {0};
    if (recv(sockfd, buff, 255, 0) <= 0)
    {
        cout << "server close." << endl;
        return;
    }
    val.clear();
    Json::Reader Read;
    if (!Read.parse(buff, val))
    {
        cout << "json anylysis wrong!" << endl;
        return;
    }

    string s = val["status"].asString();
    if (s.compare("OK") != 0)
    {
        cout << "register failed!" << endl;
        return;
    }
    login_flag = true;
    cout << "register success!" << endl;
    return;
}

void socket_client::User_Login()
{
    string tel, passwd;
    cout << "please input your phone number:" << endl;
    cin >> tel;
    cout << "please input your password:" << endl;
    cin >> passwd;

    if (tel.empty() || passwd.empty())
    {
        cout << "the tel and passwd can not be empty!" << endl;
        return ;
    }

    Json::Value val;
    val["type"] = LOGIN;
    val["usr_number"] = tel;
    val["usr_passwd"] = passwd;

    send(sockfd, val.toStyledString().c_str(), strlen(val.toStyledString().c_str()), 0);
    char buff[256] = {0};
    int n = recv(sockfd, buff, 255, 0);
    if (n <= 0)
    {
        cout << "server not received!" << endl;
        return ;
    }
    val.clear();
    Json::Reader Read;
    if (!Read.parse(buff, val))
    {
        cout << "json anylysis wrong!" << endl;
        return;
    }

    string st = val["status"].asString();
    if (st.compare("OK") != 0)
    {
        cout << "login failed!" << endl;
        return ;
    }

    login_flag = true;
    usrname = val["usr_name"].asString();
    usrnumber = tel;

    cout << "login success!" << endl;   
    return ;
}

void socket_client::User_Show_Information()
{
    Json::Value m_val;
    m_val["type"] = CHECK;
    send(sockfd, m_val.toStyledString().c_str(), strlen(m_val.toStyledString().c_str()), 0);

    char buff[4096] = {0};

    int n = recv(sockfd, buff, 4095, 0);
    //测试
    //cout << "buff:" << buff << endl;
    if (n <= 0)
    {
        cout << "server not received!" << endl;
        return ;
    }
    
    //用于反序列化
    m_val.clear();
    Json::Reader Read;
    if (!Read.parse(buff, m_val))
    {
        cout << "json anylysis wrong!" << endl;
        return;
    }

    string st = m_val["status"].asString();
    if (st.compare("OK") != 0)
    {
        cout << "Can not found!" << endl;
        return ;
    }

    int num = m_val["num"].asInt();
    if (num == 0)
    {
        cout << "There is no reservation information!" << endl;
        return ;
    }

    cout << "编号   地点名称     总票数     已预订     时间" << endl;
    for (int i = 0; i < num; i++)
    {
        cout <<"--------------------------------------------" << endl;
        cout << m_val["arr"][i]["tk_id"].asString() << "  ";
        cout << m_val["arr"][i]["add"].asString() << "  ";
        cout << m_val["arr"][i]["max"].asString() << "  ";
        cout << m_val["arr"][i]["num"].asString() << "  ";
        cout << m_val["arr"][i]["use_date"].asString() << "  " << endl;
        cout <<"--------------------------------------------" << endl;
    }

}

void socket_client::User_Subscribe_Ticket()
{
    User_Show_Information();
    cout << "please input the ticket_id which you want to subscribe." << endl;
    int index = 0;
    cin >> index;
    //有效性检查

    Json::Value val;
    val["type"] = BOOK;
    val["usrnumber"] = usrnumber;
    val["index"] = index;

    send(sockfd, val.toStyledString().c_str(), strlen(val.toStyledString().c_str()), 0);

    char buff[256] = {0};
    int n = recv(sockfd, buff, 255, 0);
    if (n <= 0)
    {
        cout << "server not received!" << endl;
        return ;
    }

    val.clear();
    Json::Reader Read;
    if (!Read.parse(buff, val))
    {
        cout << "json anylysis wrong!" << endl;
        return;
    }

    string st = val["status"].asString();
    if (st.compare("OK") != 0)
    {
        cout << "subscribe failed!" << endl;
        return ;
    }

    cout << "subscibe success!" << endl;
    return ;
    
}

//查看自己的预约信息
void socket_client::User_Show_Sub_Ticket()
{  
    Json::Value val;
    val["type"] = CHECK_OWN;
    send(sockfd, val.toStyledString().c_str(), strlen(val.toStyledString().c_str()), 0);
    
    char buff[4096] = {0};

    int n = recv(sockfd, buff, 4095, 0);
    if (n <= 0)
    {
        cout << "server not received!" << endl;
        return ;
    }

    //用于反序列化
    val.clear();
    Json::Reader Read;
    if (!Read.parse(buff, val))
    {
        cout << "json anylysis wrong!" << endl;
        return;
    }

    string st = val["status"].asString();
    if (st.compare("OK") != 0)
    {
        cout << "Can not found!" << endl;
        return ;
    }

    int num = val["num"].asInt();
    if (num == 0)
    {
        cout << "There is no your subscribe information!" << endl;
        return ;
    }

    cout << "预定编号  票务编号  地点名称   使用时间" << endl;
    for (int i = 0; i < num; i++)
    {
        cout <<"--------------------------------------------" << endl;
        cout << val["arr"][i]["yd_id"].asString() << "  ";
        cout << val["arr"][i]["tk_id"].asString() << "  ";
        cout << val["arr"][i]["addr"].asString() << "  ";
        cout << val["arr"][i]["use_date"].asString() << "  " << endl;
        cout <<"--------------------------------------------" << endl;
    }
}

//取消预约
void socket_client::User_Cancel_Sub_Ticket()
{
    //打印自己的预约信息
    User_Show_Sub_Ticket();
}

void socket_client::Run()
{
    while (running)
    {
        PirntInfo();
        switch (usr_option)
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
        case QUIT:
            running = false;
            break;

        default:
            cout << "输入无效!" << endl;
            break;
        }
    }
}

int main()
{
    socket_client cli;
    if (!cli.Connect_server())
    {
        exit(1);
    }

    cli.Run();

    return 0;
}
