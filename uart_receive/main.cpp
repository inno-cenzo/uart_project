#include "defs.h"

void print_data(unsigned char* arr, int size);
void read_serial(int serial);
int open_serial(const char* deviceName);
int read_check(int n, unsigned char *input);
int check_data(unsigned char* arr);

int main()
{
    int serial = open_serial("/dev/ttyS2");
    if (serial < 0){
        perror("SERIAL ERROR");
        return -1;
    }else{
        printf("SERIAL SUCCESS\n");
    }

    printf("Sending data: \n");
    while (1){
        read_serial(serial);

        usleep(10*1000);
    }
}


void read_serial(int serial)
{
    unsigned char input[4]={0,0,0,0};
    unsigned char response[2] = {0xa5, 0x5a};
    int n;

    n = read(serial, input, 4);
    if (read_check(n, input) !=0){
        return;
    }

    printf("Sending response: %02X %02X\n", response[0], response[1]);

    if (write(serial, response, 2) < 0){
        perror("WRITE ERROR: ");
        return;
    }

}

int read_check(int n, unsigned char *input)
{
    if (n<0){
        perror("READ ERROR: ");
        return -1;
    }
    else if (n==0){
        printf("Zero bytes letti. \n");
        return -1;
    }
    else{
        if (check_data(input) != 0){
            return -1;
        }
        print_data(input, 4);
    }
    return 0;
}

int check_data(unsigned char* arr)
{
    unsigned char data[4] = {0x80, 0xa5, 0xFF, 0x01};

    if (arr[0]==data[0] &&
        arr[1]==data[1] &&
        arr[2]==data[2] &&
        arr[3]==data[3]){
        printf("DATA SUCCESS\n");
        return 0;
    }
    else{
        printf("I bytes ricevuti non corrispondono a quelli attesi. \n");
        return -1;
    }
}

void print_data(unsigned char *arr, int size)
{
    for (int i=0; i<size; i++){
        printf("%02X ", arr[i]);
    }
}

int open_serial(const char* deviceName)
{
    int fd;
    struct termios tty;

    // ==========================
    // 1. Apri il device seriale
    // ==========================
    fd = open(deviceName, O_RDWR | O_NOCTTY);

    if (fd < 0)
    {
        perror("Errore apertura seriale");
        return -1;
    }

    // ==========================================
    // 2. Leggi configurazione attuale del seriale
    // ==========================================
    if (tcgetattr(fd, &tty) != 0) //prende parametri associati al device associato al filedescriptor
    // e li mette nell'oggetto termios tty.
    {
        perror("tcgetattr failed");
        close(fd);
        return -1;
    }

    // ==========================
    // 3. Metti tutto in RAW MODE
    // ==========================

    cfmakeraw(&tty);

    // ==================================
    // 4. Imposta baud rate 115200
    // ==================================
    cfsetispeed(&tty, B115200);
    cfsetospeed(&tty, B115200);

    // ==================================
    // 5. Configura:
    //    8 data bit
    //    even parity
    //    1 stop bit
    // ==================================

    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;      // 8 bit dati

    tty.c_cflag |= PARENB;   // abilita parity
    tty.c_cflag &= ~PARODD;  // even parity

    tty.c_cflag &= ~CSTOPB;  // 1 stop bit

    tty.c_cflag |= CREAD;    // abilita ricezione
    tty.c_cflag |= CLOCAL;   // ignora modem control lines

    // ================================
    // 6. Nessun flow control hardware
    // ================================
    tty.c_cflag &= ~CRTSCTS;

    // ================================
    // 7. Nessun flow control software
    // ================================
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);

    // =========================================
    // 8. Timeout lettura (blocking controllato)
    // =========================================
    tty.c_cc[VMIN]  = 0;   // aspetta almeno 1 byte
    tty.c_cc[VTIME] = 10;   // nessun timeout

    // ===============================
    // 9. Applica immediatamente setup
    // ===============================
    if (tcsetattr(fd, TCSANOW, &tty) != 0) // applica le impostazioni contenute in tty al device associato
    {
        perror("tcsetattr failed");
        close(fd);
        return -1;
    }

    // pulizia buffer seriale
    tcflush(fd, TCIOFLUSH);

    return fd;
}
