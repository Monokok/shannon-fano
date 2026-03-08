#ifndef SHANNONCODER_H
#define SHANNONCODER_H
#include <QObject>
//#pragma comment( lib, "bitstream" )
#include "binarytree.h"
#include "bitstream.h"
struct PrefixNode // структура данных в узле бинарного дерева
{ // передается в шаблон как параметр
    unsigned long long w;   //частота повторения символа
    unsigned char sym;      //символ
};
struct PrefixCode
{
    unsigned char len; // длина кода
    unsigned long long code; // собственно код (ограничение 64 бита)
};

class ShannonCoder : public QObject, public BinaryTree<PrefixNode>
{
    Q_OBJECT
signals:
    void progressChanged(int progress);         //сигнал об изменении progressBar'a coder'a
    void done();                                //сигнал завершения работы кодера
    void progressDecodeChanged(int progress);   //сигнал об изменении progressBar'a decoder'a
    void decodeDone();                          //сигнал о завершении работы декодера

protected:
    void WriteCodesToFile(const std::string& filename);//вывод кодов в файл
    void WriteCodesToFileRecursive(Node<PrefixNode>* node, std::ofstream& outputFile, std::string code);//вывод кодов в файл

    double delayInSeconds = 3;  //по умолчанию задержка между отправками сигналов об изменении прогресс бара в сек
    int donePercents;           //% выполнения текущей операции кодирования\декодирования
    //std::ofstream* cods;
    PrefixNode* list;           // указатель на динамический массив «таблица частот»
    PrefixCode* codes;          //указатель на динамический массив «таблица кодов»

    unsigned short count;       // количество кодируемых элементов (байт-кодов)
    unsigned char sizew;        //количество байтов, отправляемых в выходной поток при сохранении частоты //размер частоты повторений байт-кода


    Writer* writer;             // Объект для записи данных в выходной файл
    Reader* reader;             // Объект для чтения данных из входного файла
    string fnamein,             //Имя входного файла
    fnameout,                   //имя выходного файла (определяется
                                //    таким же, как и имя входного файла
                                //    за исключением расширения)
    extout;                     // Расширение имени несжатого файла
public:
    int lastEncodeResult;       // Последний результат кодирования
    int lastDecodeResult;       // Последний результат декодирования

    QString extensionForDecode;                         //расширение которое считывает из зашифрованного файла декодер
    ShannonCoder(string namein,                         //конструктор класса инициализирует объект, задает расширение сжатого файла
                 QObject *parent = 0);
    ~ShannonCoder();                                    // Деструктор класса деструктор освобождает память при удалении объекта


    bool PutFileExtension();                            // Подготавка сжатого файла для записи, +
                                                        // + сохранение в нем информации о расширении исходного файла.
                                                        // функция создает выходной поток и
                                                        // записывает в него расширение несжатого файла, возвращает: true в случае
                                                        // успешного завершения, false — если
                                                        // выходной поток не создан

    bool Statistic();                                   // определение частоты повторений
    virtual void PutStatistic();                        // Запись таблицы частот в выходной поток
    void Sort();                                        // сортировка таблицы частот по убыванию частоты
    void AddNode(unsigned long long sum,                // рекурсивная функция построения дерева Шеннона-Фано
                 unsigned char left,
                 unsigned char right,
                 Node <PrefixNode>** root);
    virtual void CreateTree();                          // функция, инициирующая создание дерева Шеннона-Фано
    void CreateCode(Node<PrefixNode>* t,                // генерация кодов
                    unsigned long long code,
                    unsigned short depth);
    bool GetFileExtension();                            // считывание из архива расширения исходного файла
    virtual void GetStatistic();                        // считывание из архива таблицы частот
    void FindSym(Node<PrefixNode>* t,                   // поиск байт-кода в дереве кодирования
                 unsigned char* sym);
    int GetStatusValue(); //progress bar



public slots:
    int Encode();   // сжатие файла
    int Decode();	// декодирование файла

};

#endif // SHANNONCODER_H
