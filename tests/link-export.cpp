#include "LinkExport.h"
#include "LinkMedia.h"
#include <QCoreApplication>
#include <QProcess>
#include <QTemporaryDir>

int main(int argc,char **argv)
{
    QCoreApplication app(argc,argv);
    QTemporaryDir files;
    if (!files.isValid() || argc!=2) return 1;
    for (const auto &extension : {"mp3","flac","m4a","ogg","wav"}) {
        const auto path=files.filePath(QString("tone.")+extension);
        if (QProcess::execute(app.arguments().at(1),{"-loglevel","error","-f","lavfi","-i",
            "sine=frequency=330:duration=0.5","-metadata","title=private-source",
            "-metadata","comment=private-draft",path})) return 2;
        const auto output = path+".clean.wav";
        if (younglion::link::exportWave(path,output,1024) || QFile::exists(output)) return 3;
        if (!younglion::link::exportWave(path,output,1000000)) return 4;
        const auto result=younglion::link::describe(output);
        QFile file(output);
        if (!result.valid() || result.size<16044 || !file.open(QIODevice::ReadOnly) ||
            file.readAll().contains("private-")) return 5;
        if (younglion::link::exportWave(path,output,1000000)) return 6;
    }
    return 0;
}
