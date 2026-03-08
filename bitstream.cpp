#include "bitstream.h"

using namespace std;
Writer::Writer(string filename)
{
    bitpos = 0;
    data = 0;
    this->filename = filename;
    fopen_s(&filestream, filename.c_str(), "wb");
}
bool Writer::isopen()
{
    if (filestream != nullptr) return true;
    else
    {
        printf("Error: %d (%s)\n", errno, strerror(errno));
        return false;
    }
    //	return filestream != nullptr;//??

}
Writer::~Writer()
{
    close();
}
int Writer::writebyte(unsigned char* buf, int count)
{
    if (filestream)
        if (!buf || count <= 0) // некорректные параметры
            return 0;
        else return fwrite(buf, 1, count, filestream);
    else return -1;
}
int Writer::writebyte(long long* buf, int count)
{
    if (filestream)
        if (!buf || count <= 0) // некорректные параметры
            return 0;
        else return fwrite(buf, 1, count, filestream);
    else return -1;
}
int Writer::writebyte(int* buf, int count)
{
    if (filestream)
        if (!buf || count <= 0) // некорректные параметры
            return 0;
        else return fwrite(buf, 1, count, filestream);
    else return -1;
}
int Writer::writebit(unsigned char bit)
{
    if (filestream)
    {
        data <<= 1; // добавление бита в байт data Эта операция сдвигает байт data влево на один бит, освобождая место для нового бита.
        data = data | (bit & 1); //: операция устанавливает
        //крайний правый бит в data в значение бита,
        //переданного в качестве аргумента bit. Она
        //выполняется путем выполнения побитовой операции ИЛИ между data и битом, причем бит берется только младший бит (bit & 1).
        ++bitpos; //увеличивает счетчик битов bitpos на единицу.
        if (bitpos == 8) // байт укомплектован
            //Этот блок проверяет, заполнен ли текущий байт data.
            //Если bitpos достигает 8 (то есть если мы записали 8 бит),
            //это означает, что текущий байт заполнен, и он может быть записан в файл.
            //Мы используем функцию fwrite() для записи байта data в выходной файл.
            //После этого счетчик bitpos сбрасывается в 0, чтобы начать запись следующего байта.
        {
            fwrite(&data, 1, 1, filestream);
            bitpos = 0;
        }
        return 1;
    }
    else return -1;
}
int Writer::flush()
{
    if (filestream)
    {
        while (bitpos != 0) // доукомплектование байта нулевыми битами
            writebit(0);
        return 0;
    }
    else return -1;
}
string Writer::getfilename()
{
    return filename;
}
void Writer::close()
{
    if (filestream)
    {
        fclose(filestream);
        filestream = nullptr;
    }
}
Reader::Reader(string filename, unsigned int bufsize)
{
    fopen_s(&filestream, filename.c_str(), "rb");
    this->bufsize = bufsize;
    filelength = 0;
    this->filename = filename;
    if (filestream)
    {
        filelength = _filelength(_fileno(filestream));
        bufer.resize(bufsize); // создание буфера
        bitpos = 8;
        data = 0;
        byteindex = 0;
        bytecount = 0;
    }
}
Reader::~Reader()
{
    close();
}
void Reader::reset()
{
    fseek(filestream, 0, 0);
}
int Reader::readbyte(unsigned char* buf, int count)
{
    if (filestream)
        if (!buf || count <= 0) // некорректные параметры
            return 0;
        else return fread(buf, 1, count, filestream);
    else return -1;
}
int Reader::readbyte(long long* buf, int count)
{
    if (filestream)
        if (!buf || count <= 0) // некорректные параметры
            return 0;
        else return fread(buf, 1, count, filestream);
    else return -1;
}
int Reader::readbyte(int* buf, int count)
{
    if (filestream)
        if (!buf || count <= 0) // некорректные параметры
            return 0;
        else return fread(buf, 1, count, filestream);
    else return -1;
}
unsigned char Reader::readbit()
{
    if (bytecount == 0 && bitpos == 8) // в буфере нет доступных
    { // байтов
        bytecount = fread(&bufer[0], 1, bufsize, filestream);
        if (!bytecount) return 2; // достигнут конец файла
        byteindex = 0;
        data = bufer[byteindex]; // берем из буфера доступный байт
        bytecount--;
        bitpos = 0;
    }
    if (bitpos == 8) // в байте нет доступных битов
    {
        byteindex++;
        bitpos = 0;
        data = bufer[byteindex]; // берем из буфера доступный байт
        bytecount--;
    }
    // выделяем старший бит
    unsigned char bit = (unsigned char)(data) >> 7;
    data <<= 1; // сдвигаем оставшиеся биты влево
    ++bitpos;
    return bit;
}
long long Reader::getfilelength()
{
    return filelength;
}
bool Reader::isopen()
{
    //return filestream != nullptr;
    if (filestream != nullptr) return true;
    else
    {
        printf("Error: %d (%s)\n", errno, strerror(errno));
        return false;
    }
}
string Reader::getfilename()
{
    return filename;
}
void Reader::close()
{
    if (filestream)
    {
        fclose(filestream);
        filestream = nullptr;
    }
}
