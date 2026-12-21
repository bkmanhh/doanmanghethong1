#include <iostream>
#include "pop3client.h"

using namespace std;

int main()
{
    Pop3Client client;

    cout << "===== POP3 CLIENT (version 2) =====\n";
    cout << "Go 'help' de xem danh sach lenh, 'quit' de thoat\n";

    client.run();

    // Neu nguoi dung go quit khi van dang ket noi thi gui QUIT cho server
    client.logoutIfNeeded();
    return 0;
}
