#include "LinkMedia.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QDataStream>
#include <cmath>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir temp;
    using namespace younglion::link;
    const auto source = temp.filePath("tone.wav");
    QFile file(source);
    if (!file.open(QIODevice::WriteOnly)) return 1;
    QDataStream out(&file);
    out.setByteOrder(QDataStream::LittleEndian);
    file.write("RIFF");
    out << quint32(36 + 320000);
    file.write("WAVEfmt ");
    out << quint32(16) << quint16(1) << quint16(1) << quint32(16000)
        << quint32(32000) << quint16(2) << quint16(16);
    file.write("data");
    out << quint32(320000);
    for (int i=0; i<160000; ++i) out << qint16(5000*std::sin(i*0.125));
    file.close();
    const auto id = describe(source);
    if (id.size != 320044 || id.hash.size() != 64 || !file.open(QIODevice::ReadOnly)) return 2;
    const auto root = temp.filePath("received");
    MediaStage stage(root);
    if (stage.begin({"../bad",id.size},1000000) || stage.begin(id,1000)) return 3;
    if (!stage.begin(id,1000000) || stage.offset() != 0 || stage.append(1, "bad")) return 4;
    if (!stage.append(0, file.read(131072))) return 5;
    stage.close();
    if (!stage.begin(id,1000000) || stage.offset()!=131072 || !stage.append(stage.offset(),file.readAll())) return 6;
    auto result = stage.finish();
    if (result.isEmpty() || describe(result).hash != id.hash) return 7;
    if (!stage.begin(id,1000000) || stage.offset()!=id.size || stage.finish()!=result) return 8;
    auto wrong = id;
    wrong.hash = QString(64,'0');
    file.seek(0);
    if (!stage.begin(wrong,1000000) || !stage.append(0,file.read(200000)) ||
        !stage.append(200000,file.readAll()) || !stage.finish().isEmpty()) return 9;
    file.close();
    if (!file.open(QIODevice::Append)) return 10;
    file.write("private tags");
    file.close();
    if (describe(source).size) return 11;
    return 0;
}
