#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "shannoncoder.h"
#include <QFileInfo>
#include <QMessageBox>
#include <QTime>
QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    QTime EncodeStart;//таймер для кодирования
    QTime DecodeStart;//таймер для декодирования

    QFileInfo* f;//для информации о файле в кодере
    QFileInfo *fd;//в декодере
    ShannonCoder *coder;
    ShannonCoder *decoder;

    /*
     * Для Encode():
     * Путь к файлу, что сжимали(расжимали) успешно последним
    */

    QString GetNameFile(QFileInfo &fInfo);
    QString GetNameFileDecoder(QFileInfo &fInfo);


    /*
     * Для подсчёта степени сжатия
    */
    qint64 UncompressedSize;//Вес несжатого файла
    qint64 CompressedSize;//Вес сжатого файла
    qint64 UncompressedSizeDecoder;//Вес несжатого файла
    qint64 CompressedSizeDecoder;//Вес сжатого файла
    /*
     * Пути файлов кодера и декодера
     */
    QString EncodePath;
    QString DecodePath;
    //Qt
    Ui::MainWindow *ui;

private slots:
    void Notification();//функция оповещения о конце работы кодера
    void NotificationAboutDecode();//функция оповещения о конце работы декодера

    void ChooseFileToEncode();//
    void ChooseFileToDecode();
    void EncodeFileByString();
    void DecodeFileByString();

};
#endif // MAINWINDOW_H
