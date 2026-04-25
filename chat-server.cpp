/* Server code in C */

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <iostream>       // std::cout
#include <thread>         // std::thread, std::this_thread::sleep_for
#include <mutex>
#include <vector>
#include <filesystem>
#include <string>
#include <map>



using namespace std;

map<string,int> clients;
mutex mtx;

    bool leer_campo(int socket, string& m, int digits)
    {
        char buffer[256];
        int n, L;
        
        n = read(socket, buffer, digits);
        if(n<=0) return false;
        buffer[n] = '\0';

        L = atoi(buffer);

        n = read(socket, buffer, L);
        if(n<=0) return false;
        buffer[n] = '\0';
        
        m = buffer;
        return true;
    }

    void convert(char* buffer, string msg, int& pos, int digits){
        int lmsg = msg.size();
        int t = lmsg;
        for(int i = digits-1; i >=0;i--){
            buffer[pos+i] = (t%10)+'0';
            t /=10;

        }

        pos+=digits;

        memcpy(buffer+pos, msg.c_str(), lmsg);

        pos+=lmsg;
        return;
    }


    void bd(char* buffer, int size, int em){
        mtx.lock();
        for(auto &par: clients){
            if(par.second!=em){
                write(par.second, buffer, size);
            }
        }
        mtx.unlock();
    }

    string g_nick(int socket){
        mtx.lock();
        for(auto &p: clients){
            if(p.second == socket){
                string nick = p.first;
                mtx.unlock();
                return nick;
            }
        }
        mtx.unlock();
        return "";
    }



    void login(int socket){

        string nickname;

        if(!leer_campo(socket, nickname,4)) return;
        mtx.lock();
        clients[nickname] = socket;
        mtx.unlock();
        
        cout << nickname << " connected\n";
        
        char ok = 'K';

        write(socket, &ok, 1);
    }

    void broadcast(int socket){
        
        string msg;
        if(!leer_campo(socket, msg, 7))return;
        
        string sr = g_nick(socket);
        char buffer[256];
        int pos = 0;

        buffer[pos++] = 'b';
        convert(buffer, sr, pos, 3);
        convert(buffer, msg, pos, 7);

        bd(buffer, pos, socket);

    }

    void unicast(int socket){
        string msg, dest;
        if(!leer_campo(socket, msg, 5)) return;
        if(!leer_campo(socket, dest, 7)) return;

        string sr = g_nick(socket);
        int target = -1;

        mtx.lock();
        for(auto&p: clients){
            if(p.first == dest){
                target = p.second;
                break;
            }
        }
        mtx.unlock();

        if(target == -1){
            char buffer[256];
            int pos = 0;
            buffer[pos++] = 'E';
            convert(buffer, "Client doesn't exist", pos,5);
            write(socket, buffer, pos);
            return;

        }

        char buffer[256];
        int pos = 0;
        buffer[pos++] = 'u';
        convert(buffer, sr, pos,7);
        convert(buffer,msg,pos,5);

        write(target,buffer, pos);


    }


    void logout(int socket){
        string nick;
        mtx.lock();
        for(auto it = clients.begin(); it!=clients.end(); ++it){
            if(it->second == socket){
                nick = it->first;
                clients.erase(it);
                break;
            }
        }
        mtx.unlock();

        cout << nick << " disconnected\n";
        close(socket);

    }

    void send_list(int socket){
        string json = "[";
        mtx.lock();
        bool first = true;
        for(auto&p: clients){
            if(!first) json+= ",";
            json += "\"" + p.first + "\"";
            first = false;
        }
        mtx.unlock();

        json += "]";

        char buffer[1024];
        int pos = 0;

        buffer[pos++] = 't';
        convert(buffer,json,pos,5);
        write(socket,buffer,pos);

    }

    void file_recep(int socket){
        string filename, size_str, dest;

        if(!leer_campo(socket, filename, 5)) return;
        if(!leer_campo(socket, size_str, 5)) return;

        int size = stoi(size_str);

        vector<char> filedata(size);

        int total = 0;
        while(total < size){
            int n = read(socket, filedata.data() + total, size - total);
            if(n <= 0) return;
            total += n;
        }

        if(!leer_campo(socket, dest, 5)) return;

        string origin = g_nick(socket);
        int target = -1;

        mtx.lock();
        for(auto&p:clients){
            if(p.first == dest){
                target = p.second;
                break;
            }
        }
        mtx.unlock();

        if(target == -1){
            char buffer[256];
            int pos = 0;
            buffer[pos++] = 'E';
            convert(buffer, "Client doesn't exist", pos,5);
            write(socket, buffer, pos);
            return;
        }

        char buffer[4096];
        int pos = 0;

        buffer[pos++] = 'f';
        convert(buffer, filename, pos, 5);

        string s_size2 = to_string(size);
        convert(buffer, s_size2, pos, 5);

        if(size > 0){
            memcpy(buffer+pos, filedata.data(), size);
            pos += size;
        }

        convert(buffer, origin, pos, 5);

        write(target, buffer, pos);
    }


    void menu(int socket){
        while(true){
            char c;
            int n = read(socket, &c, 1);
            if(n<=0) break;

            switch(c){
               case 'L':{
                //login
                login(socket);
                break;
               } 
               case 'B':{
                //broadcast
                broadcast(socket);
                break;
               }
               case 'U':{
                unicast(socket);
                break;
               }
               case 'T':{
                send_list(socket);
                break;
               }
               case 'F':{
                file_recep(socket);
                break;
               }
               case 'O':{
                logout(socket);
                return;
               }
               default:
                cout << "na";

            }

        }




    }








int main(){
    

    //socket;
    int socket_server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in d_server{};
    d_server.sin_family = AF_INET;
    d_server.sin_port = htons(5555);
    d_server.sin_addr.s_addr = INADDR_ANY;
    //bind
    if(-1 == bind(socket_server, (sockaddr*)&d_server, sizeof(d_server))){
        perror("Error bind");
        return 1;
    };
    //listen
    listen(socket_server,10);
    cout << "Server listening.." << endl;
    //accept

    cout << "CLiente conectado" << endl;
    //read
    while(true){
        int socket_client = accept(socket_server, NULL, NULL);
        if(-1 == socket_client){
            perror("No client..");
            return 1;
        }
        cout << "Nuevo cliente conectado\n";
        thread t(menu,socket_client);
        t.detach();/*
        thread t(m_client, socket_client);
        t.detach();*/
    }
    


    return 0;
}