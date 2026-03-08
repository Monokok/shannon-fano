#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFileDialog>
#include <QThread>
//#include <omp.h>


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->tabWidget->setCurrentIndex(0);
    /*
     * Настройка ProgressBar вкладок кодера и декодера
    */
    ui->EncodeProgressBar->setValue(0);
    ui->EncodeProgressBar->setRange(0, 100);
    ui->DecodeProgressBar->setValue(0);
    ui->DecodeProgressBar->setRange(0, 100);

    /*
     * Размеры переменных для подсчёта сжатия\размеров файлов
    */
    UncompressedSize = 0;
    CompressedSize = 0;
    UncompressedSizeDecoder = 0;
    CompressedSizeDecoder = 0;

    //установка начальных значений указателей на nullptr
    coder = decoder = nullptr;//сами кодер\декодер
    f = fd = nullptr;//объекты QFileInfo

    /* Элементы страницы кодера */
    ui->LenghtEncodeLabel->setText("");
    ui->ComressedFileSizeLabel->setText("");
    ui->ToEncodePercentCompressLabel->setText("");
    ui->EncodeTimeLabel->setText("");

    /* Элементы страницы декодера*/
    ui->DecodeTimeLabel->setText("");//поле в котром время
    ui->LenghtDecodeLabel->setText("");//поле веса входного файла .shf
    ui->UncomressedFileSizeLabel->setText("");//поле веса выходного раскодированного файла из файла .shf
    ui->ToDecodePercentCompressLabel->setText("");//поле степени сжатия в декодере

    //connect(that, SIGNAL(mySignal), this, SLOT(mySlot));
    /*
     * Установка связи м\у сигналами кнопок и слотами (Функциями)
     */

    connect(ui->ChooseFileForEncodeButton, SIGNAL(clicked()), this, SLOT(ChooseFileToEncode()));

    connect(ui->ChooseFileForDecodeButton, SIGNAL(clicked()), this, SLOT(ChooseFileToDecode()));

    connect(ui->EncodeButton, SIGNAL(clicked()), this, SLOT(EncodeFileByString()));

    connect(ui->DecodeButton, SIGNAL(clicked()), this, SLOT(DecodeFileByString()));
};

MainWindow::~MainWindow()
{
    //очистка памяти в деструкторе
    delete ui;
    delete coder; delete decoder;
    delete f; delete fd;
}

//выбор файла для кодирования
void MainWindow::ChooseFileToEncode()
{
    //очистка полей о последнем открытом файле
    ui->EncodeProgressBar->setValue(0);//при новом кодировании обнуляем прогресс-бар
    ui->ComressedFileSizeLabel->setText("");
    ui->ToEncodePercentCompressLabel->setText("");
    ui->EncodeTimeLabel->setText("");
    //ui->splitter->show();

    //считывание строки пути файла после указания файла в диалоге с пользователем
    QString str = QFileDialog::getOpenFileName(this,
                                               QString::fromUtf8("Открыть файл"),
                                               QDir::homePath(),//currentPath(),
                                               "All files (*.*)");
    ui->EncodeFilePathLine->setText(str);//Установка пути для файла в строке пути рядом с кнопкой
    QFileInfo f(str);//создание объекта Qt со сведениями о файле на основе строки его пути
    qint64 s = 0;//переменная куда будет считан размер файла
    s = f.size();
    UncompressedSize = s;//установка переменной в поле класса соответствующим размером
    long long size = s;//переменная для перевода размера файла в текст
    ui->LenghtEncodeLabel->setText(QString::number(size) + " байт");//установка размера файла в строке программы
    if (size == 0) ui->LenghtEncodeLabel->setText("");//если размер файла = 0 (например, выбран несуществующий файл или же диалог выбора был закрыт) - очистка строки с размером
}
//выбор файла для декодирования
void MainWindow::ChooseFileToDecode()
{
    //очищаем текстовые поля во вкладке декодера
    ui->DecodeProgressBar->setValue(0);//при новом кодировании обнуляем прогресс-бар
    ui->UncomressedFileSizeLabel->setText("");
    ui->ToDecodePercentCompressLabel->setText("");
    ui->DecodeTimeLabel->setText("");

    //в str кладём путь до файла, который выбираем в диалоге с юзером
    QString str = QFileDialog::getOpenFileName(this,
                                               QString::fromUtf8("Открыть файл"),
                                               QDir::homePath(),//currentPath(),
                                               "Shf files (*.shf);;All files (*.*)");
    //установка пути до файла в поле QLine рядом с кнопкой выбора файла
    ui->DecodeFilePathLine->setText(str);

    //создание объекта Qt с информацией о файле
    QFileInfo f(str);//в объект передаётся путь до файла
    qint64 s = 0;//переменная, куда будет считан размер файла
    s = f.size();//считываем размер
    UncompressedSizeDecoder = s;//установка переменной в поле класса соответствующим размером
    long long size = s;//вспом. переменная для перевода размера файла в удобный формат для последующей установки его в текстовое поле
    ui->LenghtDecodeLabel->setText(QString::number(size) + " байт");//установка размера файла в текстовое поле
    if (size == 0) ui->LenghtDecodeLabel->setText("");//если размер = 0 - либо файл не выбран, либо его нет - очистка поля размера файла

}


//получение имени файла из его пути после отработки кодера
//для получения размера сжатого файла
QString MainWindow::GetNameFile(QFileInfo &fInfo)
{
    try {
        QString path = fInfo.absoluteFilePath(); //путь до файла
        QString fName = fInfo.fileName();//имя файла: file.txt
        QString sfName = "";//переменная для получения имени свежесозданного файла file.shf
        QString sfPath = "";
        //получение имени файла без расширения
        for (int i = fName.size() - 1; i > 1; i--)//идём с конца строки
        {
            if (fName[i] == '.') //если встретили '.'
            {
                for (int j = 0; j <= i; j++)//- копируем всё что до неё включительно в sfName
                {
                    sfName.append(fName[j]); //получаем имя файла без расширения в формате: имя.
                }
                break;//выход из цикла i как только получили имя файла без расширения
            }

        }
        sfName += "shf"; //добавляем к имени расшрение shf: имя.shf
        //получение пути до файла
        for (int i = path.size() -1; i > 1; i--) //идём с конца строки
        {
            if (path[i] == '/')//если встретили / - копируем всё что до него включительно
            {
                for (int j = 0; j <= i; j++)//- копируем всё что до неё включительно в sfName
                {
                    sfPath.append(path[j]); //получаем путь: C:/SF/
                }
                break; //выход из цикла i
            }

        }
        sfPath += sfName; //получаем путь: C:/SF/имя.sf
        return sfPath;
    }
    catch (const std::exception& e) {
        // Обработка исключения
        //std::cerr << "An error occurred: " << e.what() << std::endl;
        QMessageBox::about(this, "Упс!", "Что-то пошло не так при обработке имени выходного файла!");
    }
    return "";
}

//получение имени файла после отработки операции декодирования
//для получения размера расжатого файла
QString MainWindow::GetNameFileDecoder(QFileInfo &fInfo)
{
    try {
        QString path = fInfo.absoluteFilePath(); //путь до файла, например: С:\file.txt
        QString fName = fInfo.fileName();//имя файла: file.txt
        QString sfName = ""; //переменная для получения имени файла без расширения
        QString sfPath = ""; //переменная для получения пути до каталога без самого файла в пути.
        for (int i = fName.size() - 1; i > 1; i--)//идём с конца строки
        {
            if (fName[i] == '.') //если встретили .
            {
                for (int j = 0; j <= i; j++)//- копируем всё что до неё включительно в sfName
                {
                    sfName.append(fName[j]); //получаем имя файла без расширения в формате: имя.
                }
                break;
            }

        }

        //ограничение в кодере - под расширение файла выделен: char[10]
        //считываем расширения файла из декодера, которое он в себя впитал при декодировании.
        //т.е. из .shf файла он узнал об оригинальном - н-р .txt-файле => txt и будет в extensionForDecode
       sfName += decoder->extensionForDecode;//декодер при разборе .shf файла из него берет оригинальное расширение
        for (int i = path.size() -1; i > 1; i--) //идём с конца строки
        {
            if (path[i] == '/')//если встретили / - копируем всё что до него включительно
            {
                for (int j = 0; j <= i; j++)//- копируем всё что до неё включительно в sfName
                {
                    sfPath.append(path[j]); //получаем путь: C:/SF/
                }
                break; //выход из цикла i
            }

        }
        sfPath += sfName; //получаем путь: C:/SF/имя.sf
        return sfPath;
    }
    catch (const std::exception& e) {
        // Обработка исключения
        //std::cerr << "An error occurred: " << e.what() << std::endl;
        QMessageBox::about(this, "Упс!", "Что-то пошло не так при обработке имени выходного файла!");
    }
    return "";
}

//функция оповещения о конце работы кодера
void MainWindow::Notification()
{
    ui->EncodeButton->setDisabled(false);//делаем активную кнопку "Кодировать"
    ui->ChooseFileForEncodeButton->setDisabled(false);//делаем активную кнопку "Выбрать файл"
    ui->EncodeTimeLabel->setText(QString::number(EncodeStart.elapsed() / 1000) + " сек.");//выводим время кодирования
    QFileInfo outF;//для подсчёта степени сжатия - обращаемся к информации о файле
    qint64 s = 0;//для размера файла
    long long siz = 0;//для перевода в qstring и вывод на экран
    switch (coder->lastEncodeResult) {//в зависимости как отработал кодер в последнем своем запуске
    case 0:// 0 — при успешном завершении;
        QMessageBox::about(nullptr, "Успех!", "Сжатый файл успешно создан!");

        //подсчитываем размер выходного файла и выводим на экран вес выходного и степень сжатия
        outF = QFileInfo(GetNameFile(*f));//qfileinfo outF
        s = outF.size();//вес
        siz = s;
        ui->ComressedFileSizeLabel->setText(QString::number(siz) + " байт");

        CompressedSize = siz;
        ui->ToEncodePercentCompressLabel->setText(QString::number(siz) + " байт");
        if (UncompressedSize < CompressedSize)//если несжатый меньше - значит отрицательная степень сжатия
            ui->ToEncodePercentCompressLabel->setText(QString::number(- (100 -((double)UncompressedSize * 100)/ (double)CompressedSize)) + "%");
        else         ui->ToEncodePercentCompressLabel->setText(QString::number(100 - ((double)CompressedSize * 100)/ (double)UncompressedSize) + "%");
        break;
    case 1: //     1 — не открыт входной поток;
        QMessageBox::warning(this, "Неуспех!", "Не удалось открыть входной поток!");
        ui->ComressedFileSizeLabel->setText("");
        ui->ToEncodePercentCompressLabel->setText("");
        ui->EncodeTimeLabel->setText("");
        break;
    case 2: //     2 — не создан выходной поток;
        QMessageBox::warning(this, "Неуспех!", "Не удалось создать выходной поток!");
        ui->ComressedFileSizeLabel->setText("");
        ui->ToEncodePercentCompressLabel->setText("");
        ui->EncodeTimeLabel->setText("");
        break;
    case 3: //     3 — не создано дерево кодирования
        QMessageBox::warning(this, "Неуспех!", "Не удалось создать дерево кодирования!");
        ui->ComressedFileSizeLabel->setText("");
        ui->ToEncodePercentCompressLabel->setText("");
        ui->EncodeTimeLabel->setText("");
        break;
    default:
        QMessageBox::warning(this, "Неуспех!", "Неизвестная ошибка!");
        ui->ComressedFileSizeLabel->setText("");
        ui->ToEncodePercentCompressLabel->setText("");
        ui->EncodeTimeLabel->setText("");
        break;

    }
}

//функция запуска процесса кодирования
void MainWindow::EncodeFileByString()
{
    ui->EncodeButton->setDisabled(true);//отключаем кнопку "Кодировать"
    ui->ChooseFileForEncodeButton->setDisabled(true);//отключаем кнопку "Выбрать файл"
    EncodeStart.start();//запуск таймера
    if (coder != nullptr) delete coder;//убираем утечку памяти - старый кодер удаляем и
    coder = new ShannonCoder(ui->EncodeFilePathLine->text().toStdString());//создаем новый кодер
    if (f != nullptr) delete f;//аналогично с qfile
    f = new QFileInfo(ui->EncodeFilePathLine->text());//выводим информацию о файле согласно указанному пути
    UncompressedSize = f->size();//считываем размер входного файла


    // Класс, который выполняет сложную работу - Coder coder;
    // Поток, в котором будет выполняться сложная работа:
    QThread* worker = new QThread;
    // Когда запустится поток, тогда начнется выполнение работы - метод encode
    connect(worker, SIGNAL(started()), coder, SLOT(Encode())); //2й параметр сигнал о начале работы: &QThread::started
    // Когда выполнение работы закончится - поток должен завершиться
    //connect(coder, SIGNAL(done()), &worker, &QThread::terminate);//SIGNAL(done()), SLOT(quit())
    connect(coder, SIGNAL(done()), worker, SLOT(quit()));
    // Переносим выполнение сложной задачи в поток
    coder->moveToThread(worker);

    // Подключаем оповещения о прогрессе к прогресс бару
    QObject::connect(coder, SIGNAL(progressChanged(int)), ui->EncodeProgressBar, SLOT(setValue(int)));
    //запускаем рабочий поток
    worker->start();
    //когда поток закончит работу - выводим уведомление (метод Notification())
    QObject::connect(worker, SIGNAL(finished()), this, SLOT(Notification()));
}

//Оповещение после отработки декодера
void MainWindow::NotificationAboutDecode()
{
    ui->DecodeButton->setDisabled(false);//делаем активную кнопку "Кодировать"
    ui->ChooseFileForDecodeButton->setDisabled(false);//делаем активную кнопку "Выбрать файл"
    ui->DecodeTimeLabel->setText(QString::number(DecodeStart.elapsed() / 1000) + " сек.");//выводим время
    QFileInfo outF;//для подсчёта степени сжатия и вывода веса файла
    qint64 s = 0;
    long long siz = 0;
    switch (decoder->lastDecodeResult) {
    case 0:// 0 — при успешном завершении;

        QMessageBox::about(nullptr, "Успех!", "Исходный файл успешно создан!");

        outF = QFileInfo(GetNameFileDecoder(*fd));
        s = outF.size();
        siz = s;
        ui->UncomressedFileSizeLabel->setText(QString::number(siz) + " байт");

        CompressedSizeDecoder = siz;
        ui->ToDecodePercentCompressLabel->setText(QString::number(siz) + " байт");
        if (UncompressedSizeDecoder < CompressedSizeDecoder)//если несжатый меньше - значит отрицательная степень сжатия
            ui->ToDecodePercentCompressLabel->setText(QString::number(- (100 -((double)UncompressedSizeDecoder * 100)/ (double)CompressedSizeDecoder)) + "%");
        else         ui->ToDecodePercentCompressLabel->setText(QString::number(100 - ((double)CompressedSizeDecoder * 100)/ (double)UncompressedSizeDecoder) + "%");
        break;
    case 1: //     1 — не открыт входной поток;
        QMessageBox::warning(this, "Неуспех!", "Не удалось открыть входной поток!");
        ui->UncomressedFileSizeLabel->setText("");
        ui->ToDecodePercentCompressLabel->setText("");
        ui->DecodeTimeLabel->setText("");
        break;
    case 2: //     2 — не создан выходной поток;
        QMessageBox::warning(this, "Неуспех!", "Не удалось создать выходной поток!");
        ui->UncomressedFileSizeLabel->setText("");
        ui->ToDecodePercentCompressLabel->setText("");
        ui->DecodeTimeLabel->setText("");
        break;
    case 3: //     3 — не создано дерево кодирования
        QMessageBox::warning(this, "Неуспех!", "Не удалось создать дерево кодирования!");
        ui->UncomressedFileSizeLabel->setText("");
        ui->ToDecodePercentCompressLabel->setText("");
        ui->DecodeTimeLabel->setText("");
        break;
    default:
        QMessageBox::warning(this, "Неуспех!", "Неизвестная ошибка!");
        ui->UncomressedFileSizeLabel->setText("");
        ui->ToDecodePercentCompressLabel->setText("");
        ui->DecodeTimeLabel->setText("");
        break;
    }
}

//Функция запуска процесса декодирования
void MainWindow::DecodeFileByString()
{
    ui->DecodeButton->setDisabled(true);//отключаем кнопку "Кодировать"
    ui->ChooseFileForDecodeButton->setDisabled(true);//отключаем кнопку "Выбрать файл"
    DecodeStart.start();//запуск таймера
    if (decoder != nullptr) delete decoder;//убираем утечку памяти
    decoder = new ShannonCoder(ui->DecodeFilePathLine->text().toStdString());//создаем новый кодер
    if (fd != nullptr) delete fd;//аналогично с qfileinfo убираем утечку памяти
    fd = new QFileInfo(ui->DecodeFilePathLine->text());//выводим информацию о файле согласно указанному пути
    UncompressedSizeDecoder = fd->size();//считываем размер входного файла


    // Класс, который выполняет сложную работу - Coder coder;
    // Поток, в котором будет выполняться сложная работа:
    QThread* worker = new QThread;
    // Когда запустится поток, тогда начнется выполнение работы - метод encode
    connect(worker, SIGNAL(started()), decoder, SLOT(Decode())); //2й параметр: &QThread::started
    // Когда выполнение работы закончится - поток должен завершиться
    connect(decoder, SIGNAL(decodeDone()), worker, SLOT(quit()));
    // Переносим выполнение сложной задачи в поток
    decoder->moveToThread(worker);
    // Подключим оповещения об изменении прогресса декодирования к прогресс бару
    QObject::connect(decoder, SIGNAL(progressDecodeChanged(int)), ui->DecodeProgressBar, SLOT(setValue(int)));
    // Запустим рабочий поток - он вызовет метод Decode() сам.
    worker->start();
    // Когда поток закроется - финиширует работу - вывод оповещения в методе NotificationAboutDecode()
    QObject::connect(worker, SIGNAL(finished()), this, SLOT(NotificationAboutDecode()));
}
