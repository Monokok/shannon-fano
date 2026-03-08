#include "shannoncoder.h"
#include "fstream"
//#include <omp.h>
#include <qdebug.h>
#include <qmessagebox.h>
#include <QString>
#include <QElapsedTimer>
ShannonCoder::ShannonCoder(string namein, QObject *parent) : QObject(), BinaryTree()
{
    lastDecodeResult = -1;      //код последнего результата декодирования
    lastEncodeResult = -1;      //код последнего результата кодирования
    donePercents = 0;           //текущий % выполнения кодирования\раскодирования
    //cods = new ofstream("codes.csv", /*ios::binary|*/ios::out);
    fnamein = namein;           // Имя входного файла
    extout = "shf";             // расширение выходного файла
    reader = NULL;
    writer = NULL;
    codes = NULL;
    list = NULL;
    count = 0;                  // количество кодируемых элементов
}

ShannonCoder::~ShannonCoder()
{
    if (reader)
        delete reader;
    if (writer)
        delete writer;
    delete list;
    delete codes;
    fnamein.erase();
    fnameout.erase();
}

// Подготовка сжатого файла для записи и сохранение в нем информации о расширении исходного файла.
bool ShannonCoder::PutFileExtension()
{
     // Создание буферов для пути и расширения файла
    char* path = new char[255],              //путь
            * ext = new char[10];            //расширение

    // Находим позицию первой точки в имени файла
    int ind = fnamein.find('.');

    // Считаем количество точек в имени файла - т.к. их может быть больше чем одна
    int tmp = 0; //счётчик символа '.' в имени файла
    for (size_t i = 0; i < fnamein.length(); i++)
    {
        if (fnamein[i] == '.') tmp++;//кол-во всех точек
    }

    // Находим количество символов до последней точки (расширения файла)
    int temp = 0;//кол-во символов до .расширенияФайла
    for (size_t i = 0; i < fnamein.length(); i++)
    {
        if (fnamein[i] == '.')
        {
            temp++;//
            if (temp == tmp)
            {
                ind = i;
                break;
            }
        }
    }

    //выделение имени исходного файла
    fnamein.copy(path, ind + 1);        //путь
    path[ind + 1] = '\0';               //знак-терминатор
    string pathout = string(path);      //путь выходного файла

    // выделение расширения исходного файла
    fnamein.copy(ext, fnamein.size() - ind - 1, ind + 1);
    ext[fnamein.size() - ind - 1] = '\0';
    int len = fnamein.size() - ind - 1;

    // Строим новое имя для сжатого файла, добавляя к имени исходного файла расширение ".shf"
    fnameout = pathout + extout;
    writer = new Writer(fnameout);

    // Фиксируем расширение файла в переменной, из которой потом его считаем
    for (int i = 0; i < 10; i ++)
    extensionForDecode.append(ext[i]);

    // Если удалось открыть файл для записи
    if (writer->isopen())
    {
        // Записываем длину расширения
        writer->writebyte(&len);
        // Записываем расширение
        writer->writebyte((unsigned char*)ext, strlen(ext));
        return true;
    }
    else return false;
}

// определение частоты повторений
bool ShannonCoder::Statistic()
{
    unsigned char c;            // Переменная для хранения считанного байта из файла
    unsigned long long flen = reader->getfilelength(); // Получение длины файла
    // Подсчет частоты повторений каждого байта в файле
    for (long long i = 0; i < flen; i++)
    {
        reader->readbyte(&c);       // Считывание байта из файла
        list[c].w++;                // Увеличение счетчика частоты для символа c
    }

    ofstream flist;
    flist.open("list.txt");
    // Заполнение символов в массиве list и вывод символов с частотой в DebugList
    for (int i = 0; i < 256; i++)
    {
        list[i].sym = (unsigned char)i; // Каждому элементу таблицы частот list присваивается символ (ПРиведение типов --- т.к. sym как uchar. В результате тут происходит получение символа ASCII кода
        if (list[i].w != 0)
        {
            //если символ имеет повторение - есть в файле то выводим в debug file
            if (list[i].sym == '\n') flist << "i = : " << i << " sym= New line" << " " << "w= " << list[i].w << '\n';
            else if (i == 13) flist << "i = : " << i << " sym= Carriage transfer" << " " << "w= " << list[i].w << '\n';
                else
            flist << "i = : " << i << " sym= " << list[i].sym << " " << "w= " <<list[i].w << '\n';
        }

    }
    flist.close();

    // Подготовка выходного файла (что будет сжат) для записи и сохранение в нем информации о расширении исходного файла.

    if (PutFileExtension())
    {
        writer->writebyte((long long*)&flen); // запись длины файла
        PutStatistic(); // запись частот в выходной поток
        reader->reset(); //установка позиции чтения файла в начало
        return true;
    }
    else return false;
    //т.е. на текущем этапе получается в файле есть:
    //  длина расширения - 10
    //  само расширение - .txt/.png и любые другие
    //  длина файла - который был входным потоком
    //  частоты
}


//запись таблицы частот(первых 256 значений ascii) в файл
void ShannonCoder::PutStatistic()
{
    ofstream putStat("PutStatistic.txt");
    putStat << "What is writing in OUT method PutStatistic()\n";
    writer->writebyte(&sizew);
    for (int i = 0; i < 256; i++)
    {
        putStat << "Symbol: " << list[i].sym << " | Write in OUT - Hex Format (w): " << (int*)&list[i].w << " w = " << list[i].w <<'\n';
        writer->writebyte((int*)&list[i].w, sizew);//запись частоты по 4 байта т.к. частота - число типа int.
     }
}

void ShannonCoder::Sort()
{
    //если изначальный входной поток был размером 0 байт (пустой файл) - будет сыпаться ошибка segmentation fault
    //в цикле на i = 1
    //обработка в try catch не приводит к нужному результату - проверка размера файла != 0 в Mainwindow
    try
    {
        unsigned short i, j;
        //unsigned char ch;
        bool sort = false;
        PrefixNode t;
        // сортировка методом "пузырька"
        for (i = 0; i < 255 && !sort; i++)
        {
            sort = true;
            for (j = 255; j > i; j--)
                if (list[j - 1].w < list[j].w)
                {
                    t = list[j];
                    list[j] = list[j - 1];
                    list[j - 1] = t;
                    sort = false;
                }
        }
        // определение количества значимых байт-кодов
        for (count = 255; count >= 0 && !list[count].w; count--);
        count++;
    }  catch (const std::exception& e) {
        qDebug() << "An error occurred Sort Method in ChannonCoder: " << e.what() << '\n';
    }
}


//добавление узла в дерево - Каждый узел дерева представляет собой часть диапазона символов и их суммарную частоту.
void ShannonCoder::AddNode(unsigned long long sum, unsigned char left, unsigned char right, Node<PrefixNode> **root)
{
    // Если индекс левого элемента меньше индекса правого элемента
    if (left < right)
    {
        // Вычисление полусуммы
        long long halfsum = sum / 2, currsum = 0;
        unsigned short i, middle;
        // Создание нового узла с указанием суммы и символа 0
        *root = CreateNode({ sum, 0 });
        // Находим середину диапазона, где сумма превышает полусумму
        for (i = left; currsum < halfsum; i++)
            currsum += list[i].w;
        // Определение середины, ближайшей к полусумме
        if (halfsum - (currsum - list[i - 1].w) < currsum - halfsum)
        {
            middle = i - 2;
            currsum -= list[i - 1].w;
        }
        // Проверка на граничные условия
        else middle = i - 1;
        if (middle == right) middle--;
         // Рекурсивно добавляем левую и правую части в дерево
        AddNode(currsum, left, middle, &((*root)->left));
        AddNode(sum - currsum, middle + 1, right, &((*root)->right));
    }
    else
        *root = CreateNode({ sum, list[left].sym });
}

void ShannonCoder::CreateTree()
{
    // Сортируем символы по их весам
    Sort();

    // Вычисляем сумму весов (частот) всех символов
    long long sum = 0;
    for (int i = 0; i < count; i++)
        sum += list[i].w;

    // Если есть хотя бы один символ, создаем дерево
    if (count > 0)
    {
        // Индексы левого и правого краев списка символов (который уже отсортирован ранее)
        unsigned char left = 0, right = count - 1;
        // Добавляем узел в дерево с указателем на корень
        AddNode(sum, left, right, &root);
    }
}

void ShannonCoder::WriteCodesToFileRecursive(Node<PrefixNode>* node, std::ofstream& outputFile, std::string code) {
    if (node != nullptr) {
        if (node->left == nullptr && node->right == nullptr) {
            // Если это лист, записываем информацию о коде символа в файл
            outputFile << "Symbol: " << node->data.sym  << " W = " << node->data.w << " , Code: " << code << std::endl;
        }
        else
        {
        // Рекурсивно вызываем функцию для левого поддерева
        WriteCodesToFileRecursive(node->left, outputFile, code + "0");

        // Рекурсивно вызываем функцию для правого поддерева
        WriteCodesToFileRecursive(node->right, outputFile, code + "1");
        }
    }
}

void ShannonCoder::WriteCodesToFile(const std::string& filename)
{
    //QString filename = "Codes.txt";
    std::ofstream outputFile(filename);

        if (!outputFile.is_open()) {
            // Обработка ошибки открытия файла
            qDebug() << "Unable to open file: " << '\n';
            return;
        }

        // Вызываем рекурсивную функцию для записи информации о кодировании символов
        WriteCodesToFileRecursive(root, outputFile, "");

        outputFile.close();
}

// построение таблицы кодов - кодирование - присвоение кодов символам
void ShannonCoder::CreateCode(Node<PrefixNode> *t, unsigned long long code, unsigned short depth)
{   //Для каждого листа (конечного узла) дерева, т.е. символа, устанавливается его код и длина кода.
    //ofstream createCodes("CreateCodesByEncoder.txt", ios::app);
    // Проверяем, существует ли узел
    if (t != NULL)
    {
        // Если узел не имеет дочерних узлов (т.е. это лист дерева)
        if (!t->left && !t->right)
        {
            // Устанавливаем код и его длину для символа
            codes[t->data.sym].len = depth; // Длина кода для символа
            codes[t->data.sym].code = code; // Код символа

        }
        // Рекурсивно вызываем функцию для левого поддерева
        CreateCode(t->left, code, depth + 1);
        // Увеличиваем код, чтобы начать генерировать коды для правого поддерева
        // Код для правого поддерева должен отличаться от кода для левого поддерева
        code += 1 << depth;// 1 << depth будет давать степень двойки
        // Рекурсивно вызываем функцию для правого поддерева
        CreateCode(t->right, code, depth + 1);

    }
}

int ShannonCoder::Encode()
//     функция сжимает входной файл,
//     возвращает:
//     0 — при успешном завершении;
//     1 — не открыт входной поток;
//     2 — не создан выходной поток;
//     3 — не создано дерево кодирования
{
    QElapsedTimer timer; //таймер для подсчёта кол-ва времени кодирования
    double currentTime = 0; //переменная для времени
    reader = new Reader(fnamein); // "читатель" входного потока открытие потока файлового и создание буфера
    if (reader->isopen())//при открытии входного потока
    {
        ofstream tempF("WhatIsWritingEncoder.txt");
        tempF << "WhatIsWritingEncoder\n";

        list = new PrefixNode[256]; // выделение памяти под таблицу частот
        codes = new PrefixCode[256]; // выделение памяти под таблицу кодов
        memset(codes, 0, sizeof(PrefixCode) * 256); //обнуление массива codes
        memset(list, 0, sizeof(PrefixNode) * 256); //обнуление массива list
        sizew = 4; // размер частоты повторений байт-кода
        if (Statistic()) // сбор статистики
        {

            CreateTree(); // построение дерева
            if (root)
            {
                CreateCode(root, 0, 0); // построение дерева-таблицы кодов - кодирование - присвоение кода каждому символу
                WriteCodesToFile("CodesByCoder.txt");//выводим коды в файл для ознакомления
                unsigned long long flen = reader->getfilelength();//длина входного файла
                unsigned char c;//символ

                //файл для отладки кодов

                timer.start();//начинаем отсчёт таймера
                // #pragma omp parallel for schedule(dynamic)
                for (long long i = 0; i < flen; i++) //идём по длине входного файла
                {
                    reader->readbyte(&c);// Считываем байт из исходного файла
                    //#pragma omp parallel for schedule(dynamic)
                    for (int k = 0; k < codes[c].len; k++)//идём по длине кода считанного байта
                    {
                        currentTime += timer.elapsed();//на каждой итерации прибавляем прошедшое время, если оно больше delayInSeconds сек - отправляем
                        donePercents = (i * 100 / flen);
                        // Отправить оповещение о прогрессе
                        /*if (donePercents % 5 == 0)*/
                        //if ((currentTime) >= delayInSeconds * 1000) //elapsed - возврат миллисекунд
                        if (donePercents % 5 == 0)
                        { emit progressChanged(donePercents); currentTime = 0; }//если прошло 3 секунды - обновляем проценты и отправляем сообщение


                        // запись кода в файл, начиная с младшего бита. н-р 5 = bit примет значения = 1, 0, 1.
                        unsigned char bit = (codes[c].code << (63 - k)) >> 63;
                        // table << codes[k].code << " " << codes[k].len << "\n";
                        writer->writebit(bit);
                    }
                }
                writer->flush(); // доукомплектование байта нулевыми битами
                writer->close();
                reader->close();

                //кол-во выполненных %
                donePercents = 100;
                // Отправить сигнал о завершении
                emit done();
                // установка условного обозначения в переменную, которую после считаем из окна
                lastEncodeResult = 0;
                //Отправка сигнала об изменении
                emit progressChanged(donePercents);
                return 0; //успех
            }
            emit done();
            lastEncodeResult = 3;
            return 3;
        }
        emit done();
        lastEncodeResult = 2;
        return 2;
    }
    emit done();
    lastEncodeResult = 1;
    return 1;
}

bool ShannonCoder::GetFileExtension()
{

    try {

        int ex;
        int k = reader->readbyte(&ex); // ex - всегда будет 10. Чтение длины расширения файла из входного потока в ex
        char* path = new char[255], * ext = new char[ex + 1]; // Выделение памяти под массивы для пути и расширения файла

        //Находим имя исходного файла из имени входного потока
        int ind = fnamein.find('.'); // Индекс первой точки в имени файла

        int tmp = 0; //счётчик символа '.' в имени файла
        for (size_t i = 0; i < fnamein.length(); i++)
        {
            if (fnamein[i] == '.') tmp++;// Подсчет количества точек в имени файла
        }
        int temp = 0;

        for (size_t i = 0; i < fnamein.length(); i++)// Поиск индекса последней точки в имени файла
        {
            if (fnamein[i] == '.')
            {
                temp++; // Счетчик точек
                if (temp == tmp)
                {
                    ind = i;// Запоминание индекса последней точки в имени файла
                    break;
                }
            }
        }

        fnamein.copy(path, ind + 1);  // Копирование пути из имени файла (БЕЗ SHF)
        path[ind + 1] = '\0'; // Установка завершающего нуля в массиве пути
        reader->readbyte((unsigned char*)ext, ex);// Чтение расширения файла (ex байт)
        ext[ex] = '\0';// Установка завершающего нуля в массиве расширения файла



        //нахождение расширения файла
        for (size_t i = 0; i < ex + 1; i++){
            if (ext[i] == '\0') break;//нашли терминатор - вышли. т.к. за ним мусор в виде нулей
            extensionForDecode.append(ext[i]);// Добавление символов расширения к строке расширения для декодирования
        }
        fnameout = strcat(path, ext);// Объединение пути и расширения файла для получения имени выходного файла
        writer = new Writer(fnameout);// Создание объекта для записи в файл

        if (writer->isopen()) return true; // Проверка успешного открытия выходного файла
        else return false;// Возврат false в случае неудачи открытия файла
    } catch (...) {
        return false;// Возврат false в случае возникновения исключения
    }
}

void ShannonCoder::GetStatistic()//функция считывания таблицы частот из .shf файла
{
    reader->readbyte(&sizew);//считывание по 4 байта
    for (int i = 0; i < 256; i++)
    {
        reader->readbyte((int*)&list[i].w, sizew);//считывание частоты
        list[i].sym = (unsigned char)i;//заполнение таблицы частот
    }
}

//осуществляет поиска символа в дереве префиксных кодов (t), соответствующего текущему биту во входном потоке данных
void ShannonCoder::FindSym(Node<PrefixNode> *t, unsigned char *sym)//указатель t на текущий узел в дереве и указатель sym, в который будет записан найденный символ.
{
    if (!t->left && !t->right)//Если текущий узел является листовым узлом (то есть не имеет дочерних узлов),
        //то в символ sym записывается символ, хранящийся в этом листовом узле (t->data.sym).
    {
        *sym = t->data.sym;
    }
    else
    {//Если текущий узел не является листовым, то считывается
        //бит из входного потока данных с помощью reader->readbit().
        //Если считанный бит равен 0, то рекурсивно вызывается функция
        //FindSym для левого потомка текущего узла (t->left), иначе вызывается для правого потомка (t->right).
        unsigned char c = reader->readbit();
        if (!c)
            FindSym(t->left, sym);
        else FindSym(t->right, sym);
    }
}//Процесс продолжается, пока не будет найден листовой узел, содержащий искомый символ.

//Декодер
int ShannonCoder::Decode()
{
    QElapsedTimer timer;//таймер для подсчёта времени
    double currentTime = 0;//переменная для хранения времени
    lastDecodeResult = -1;//id последней операции (-1 = не запускался)
    reader = new Reader(fnamein);//создание класса для чтения файла
    if (reader->isopen())
    {
        if (GetFileExtension())//на этом этапе мы получим выходной пустой файл н-р C:\SF\cat.txt
        {
            list = new PrefixNode[256]; // таблица частот
            codes = new PrefixCode[256]; // таблица кодов инциализировали место в ОЗУ
            memset(codes, 0, sizeof(PrefixCode) * 256); // очистили всё нулями
            memset(list, 0, sizeof(PrefixNode) * 256);// очистили всё нулями
            unsigned long long flen, count = 0; //длина и количество итераций (для Qt и ProgressBar'a)
            reader->readbyte((long long*)&flen);//считываем из .shf файла длину Исходного файла
            GetStatistic();//функция считывания таблицы частот из .shf файла --- считывание 256 целочисленных (int) значений частот
            CreateTree();//сортировка таблицы частот и создание дерева - рекурсивное деление ТЧ на приблизительно равные части вплоть до отд. символов
            if (root)
            {
                unsigned char c;

                timer.start();
                while (count < flen)//цикл - пока исходный файл не восстановится полностью
                {
                    currentTime += timer.elapsed();//на каждой итерации прибавляем прошедшое время, если оно больше delayInSeconds сек - отправляем

                    FindSym(root, &c);//считывание символа и нахождение его префиксного кода
                    writer->writebyte(&c);//запись расшифрованного символа
                    //текущий % выполнения деколирования (для Qt ProgressBar'a)
                    donePercents = (count * 100 / flen);
                    // Отправить оповещение о прогрессе
                    //if ((currentTime / 1000) >= delayInSeconds) //elapsed - возврат миллисекунд
                    if (donePercents % 5 == 0)//если процент = 5 10 15 20... 90 95 100 - отправка сигнала для обновления прогресс бара
                    { emit progressDecodeChanged(donePercents);
                        currentTime = 0;
                    }
                    count++;//итерация++
                }
                writer->flush();// доукомплектование байта нулевыми битами
                writer->close();//закрытие потока для записи (выходного)
                reader->close();//закрытие входного потока из котрого считывали данные
                donePercents = 100;//изменили текущий процент
                emit progressDecodeChanged(donePercents);//оповестили что дошли до 100% прогресс бар
                // Отправить оповещение о завершении
                // QMessageBox::about(nullptr, "Ok!", "Всё!");
                emit decodeDone();
                lastDecodeResult = 0;
                return 0;
            }

            else
            {
                emit decodeDone();
                lastDecodeResult = 3;
                return 3;
            }
        }
        else
        {
            emit decodeDone();
            lastDecodeResult = 2;
            return 2;
        }
    }
    else
    {
        emit decodeDone();
        lastDecodeResult = 1;
        return 1;
    }
}

int ShannonCoder::GetStatusValue()
{
    return donePercents;
}




