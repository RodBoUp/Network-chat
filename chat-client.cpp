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
  #include <string>
  #include <mutex>
  #include <vector>
  #include <map>
  #include <filesystem>
  using namespace std;
  mutex mtx;




  void convert(char* buffer, string msg, int& pos, int digits){
    int lmsg= msg.size();
    int t = lmsg;
    for(int i = digits-1; i>=0;i--){
      buffer[pos+i] = (t%10)+'0';
      t /= 10;
    }
    pos+= digits;
    memcpy(buffer+pos, msg.c_str(), lmsg);
    pos+= lmsg;
  }


  string leer_mensaje(){
    string mensaje;
    char c;
    while(cin.get(c) && c != '\n'){
      mensaje+=c;
    }
    return mensaje;
  }



  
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
    
  void recibir_mensaje(int socket){
      while(true){
          char c;
          int n = read(socket, &c, 1);
          if(n <= 0) return;

          switch(c){
              case 'b':{
                  string nick, msg;
                  if(!leer_campo(socket, nick, 3)) return;
                  if(!leer_campo(socket, msg, 7)) return;

                  cout << "\r\33[K";
                  cout << nick << ": " << msg << endl;
                  cout << "Option: " << flush;
                  break;           
              }

              case 'u':{
                  string nick, msg;
                  if(!leer_campo(socket, nick, 7)) return;
                  if(!leer_campo(socket, msg, 5)) return;

                  cout << "\r\33[K";
                  cout << nick << " (privado): " << msg << endl;
                  cout << "Option: " << flush;
                  break;
              }
              
              case 't':{
                  string list;
                  if(!leer_campo(socket, list, 5))return;

                  cout << "\r\33[K"<< "Usuarios: "<< list << endl;
                  cout << "Option: " << flush;
                  break;
              }

              case 'f':{
                string filename, size_str, origin;
                if(!leer_campo(socket,filename, 5)) return;
                if(!leer_campo(socket,size_str, 5)) return;

                int size = stoi(size_str);
                char filedata[2048];
                int n = read(socket, filedata, size);
                if(n<=0) return;

                if(!leer_campo(socket, origin, 5)) return;

                string wname = "recv_" + filename;
                FILE* f = fopen(wname.c_str(), "wb");
                fwrite(filedata, 1, size, f);
                fclose(f);

                cout << "\r\33[K";
                cout << origin << ": " << wname << endl;
                cout << "Option: "<< flush;
                break;

              }

              case 'E':{
                  string msg;
                  if(!leer_campo(socket, msg, 5)) return;

                  cout << "\r\33[K";
                  cout << "Error: " << msg << endl;
                  cout << "Option: " << flush;
                  break;      
              }

              case 'K':{
                  cout << "\r\33[K";
                  cout << "Login ok\n";
                  cout << "Option: " << flush;
                  break;      
              }
          }
      }
  }

//menu--------------------------------------------------
  void login(int socket){
    char buffer[256];
    int pos = 0;
  
    cout << "nickname: ";
    string nick = leer_mensaje();
  
    buffer[pos++] = 'L';
    convert(buffer,nick,pos,4);
    write(socket,buffer,pos);
    
  }

  void send_bd(int socket){
    char buffer[256];
    int pos = 0;

    buffer[pos++] = 'B';
    cout << "message: ";
    string msg = leer_mensaje();
    
    convert(buffer,msg,pos,7);
    write(socket,buffer,pos);
  }

  void unicast(int socket){

    char buffer[256];
    int pos = 0;
    buffer[pos++] = 'U';

    cout << "message: ";
    string msg = leer_mensaje();
    convert(buffer, msg, pos, 5);
    
    cout << "to: ";
    string dest = leer_mensaje();
    
    convert(buffer, dest, pos, 7);
    write(socket, buffer, pos);
  }

  void logout(int socket){
    char c = 'O';
    write(socket,&c, 1);
  }

  void list(int socket){
    char c = 'T';
    write(socket, &c, 1);
  }

 void send_file(int socket){
    cout << "File name: ";
    string filename = leer_mensaje();

    FILE* f = fopen(filename.c_str(), "rb");
    if(!f){
        cout << "No se pudo abrir el archivo\n";
        return;
    }

    // Obtener tamaño
    fseek(f,0,SEEK_END);
    int size = ftell(f);
    rewind(f);

    // Leer archivo (dinámico)
    vector<char> filedata(size);
    if(size > 0){
        fread(filedata.data(),1,size,f);
    }
    fclose(f);

    cout << "to: ";
    string dest = leer_mensaje();

    char buffer[4096];
    int pos = 0;

    buffer[pos++] = 'F'; 

    convert(buffer, filename, pos, 5);

    string s_size = to_string(size);
    convert(buffer, s_size, pos, 5);

    if(size > 0){
        memcpy(buffer+pos, filedata.data(), size);
        pos += size;
    }

    convert(buffer, dest, pos, 5);

    write(socket, buffer, pos);
}








  void menu(int socket){
    login(socket);

    thread t(recibir_mensaje, socket);
    t.detach();

      while(true){
        cout << "-------------------------------------------\n"<<endl;
        cout << "choose an Option:\n(O) Logout\n(B) Broadcast\n(T) List \n(F) Send File\n(U) Unicast\n"<< endl;
        char c;
        cin >> c;
        cin.ignore();
        cout <<"-------------------------------------------\n";

        switch(c){
          case 'B':
            send_bd(socket);
            break;
          
          case 'U':
            unicast(socket);
            break;
          case 'T':
            list(socket);
            break;
          case 'F':
            send_file(socket);
            break;
          case 'O':
            logout(socket);
            return;

          default:
            cout << "Choose a correct option\n";
        }


      }

  }

  


  

 
  int main(){
  //socket
    
    int socket_client = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in d_server{};
    d_server.sin_family = AF_INET;
    d_server.sin_port = htons(5555);
    inet_pton(AF_INET, "127.0.0.1", &d_server.sin_addr);
    connect(socket_client, (sockaddr*)&d_server, sizeof(d_server));

    menu(socket_client);


    close(socket_client);
  }