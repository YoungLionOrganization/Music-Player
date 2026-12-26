#include "LinkIdentity.h"
#include <QCoreApplication>
#include <QFile>
#include <QTemporaryDir>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir a, b;
    if (!a.isValid() || !b.isValid()) return 1;
    using younglion::link::Identity;
    Identity alice, again, bob;
    if (!alice.open(a.path()) || !again.open(a.path()) || !bob.open(b.path()) ||
        alice.id != again.id || alice.id == bob.id || alice.pin() == bob.pin() ||
        alice.pin() != again.pin() || alice.pin().size() != 64) return 2;
    if (alice.trusted(bob.id, bob.pin()) || !alice.remember(bob.id, bob.pin()) ||
        !again.open(a.path()) || !again.trusted(bob.id, bob.pin()) ||
        again.trusted(bob.id, alice.pin()) || again.remember(bob.id, alice.pin()) ||
        !again.forget(bob.id) || !alice.open(a.path()) || alice.trusted(bob.id, bob.pin())) return 3;
    QFile file(a.filePath("identity"));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return 4;
    file.write("corrupt");
    file.close();
    return again.open(a.path()) ? 5 : 0;
}
