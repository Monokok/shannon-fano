#ifndef BITSTREAM_H
#define BITSTREAM_H

#include <cstdio>
#include <string>
#include <vector>
#include <io.h>
#include <string>
#include <vector>

using namespace std;
class Writer
{
private:
    int bitpos;         // Позиция текущего бита
    unsigned char data; // Байт данных для записи
    FILE* filestream;   // Указатель на файловый поток
    string filename;    // Имя файла
public:
    // Конструктор класса Writer
    Writer(string filename);
    // Метод для проверки открытости файла
    bool isopen();
    // Метод для записи байтового буфера в файл
    int writebyte(unsigned char* buf, int count = 1);
    // Метод для записи 64-битных чисел в файл
    int writebyte(long long* buf, int count = 8);
    // Метод для записи 32-битных чисел в файл
    int writebyte(int* buf, int count = 4);
    // Метод для записи одного бита в файл
    int writebit(unsigned char bit);
    // Метод для сброса буфера и записи данных в файл
    int flush();
    // Метод для закрытия файла
    void close();
    // Деструктор класса Writer
    ~Writer();
    // Метод для получения имени файла
    string getfilename();
};
class Reader
{
    unsigned int bufsize;           // Размер буфера чтения
    unsigned char data;             // Байт данных для чтения
    int bitpos;                     // Позиция текущего бита
    long byteindex, bytecount;      // Индекс текущего байта и общее количество байт в буфере
    vector <unsigned char> bufer;   // Буфер для хранения прочитанных данных
    string filename;                // Имя файла
    FILE* filestream;               // Указатель на файловый поток
    long long filelength;           // Длина файла
public:
    // Конструктор класса Reader
    Reader(string filename, unsigned int bufsize = 4096);
    // Деструктор класса Reader
    ~Reader();
    //установка позиции чтения файла в начало
    void reset();
    // Метод для чтения байтов из файла
    int readbyte(unsigned char* buf, int count = 1);
    // Метод для чтения 64-битных чисел из файла
    int readbyte(long long* buf, int count = 8);
    // Метод для чтения 32-битных чисел из файла
    int readbyte(int* buf, int count = 4);
    // Метод для чтения одного бита из файла
    unsigned char readbit();
    // Метод для получения длины файла
    long long getfilelength();
    // Метод для проверки открытости файла
    bool isopen();
    // Метод для получения имени файла
    string getfilename();
    // Метод для закрытия файла
    void close();
};
#endif // BITSTREAM_H
