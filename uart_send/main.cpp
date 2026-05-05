#include "defs.h"

int open_serial(const char* deviceName);
void read_serial(int serial);
int read_check(int n, unsigned char *input);

int main()
{
    int serial = open_serial("/dev/ttyS0");
    if (serial < 0){
        perror("SERIAL ERROR");
        return -1;
    }else{
        printf("SERIAL SUCCESS\n");
    }

    unsigned char test[4] = {0x80, 0xa5, 0xFF, 0x01};
    printf("Sending data: \n");
    while (1){
        if (write(serial, test, 4) != 4){
            perror("WRITE ERROR: ");
        }
        tcdrain(serial);
        read_serial(serial);

        usleep(50*1000);
    }
}


void read_serial(int serial)
{
    unsigned char input[2]={0,0};
    int n;

    n = read(serial, input, 2);
    read_check(n, input);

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
        printf("Bytes letti: %d\n",n);
        for (int i=0; i<n; i++){
            printf("%02X ", input[i]);
        }
        printf("\n");
    }
    return 0;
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
