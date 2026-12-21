// Applies one change to a save and prints the result, so that parity.sh can compare it with what the Ruby code does.
//   engine-cli <file> json|roundtrip|cheats
//   engine-cli <file> cheat <name> | zone <slug> check|force|ignore | add|remove <tool> | force-add <tool>
//   engine-cli <file> journal <add unseen: 0|1> <include fixed: 0|1>
#include "gamedata.h"
#include "savefile.h"

#include <iostream>

int main(int argc, char *argv[])
{
    const std::vector<std::string> args(argv + 1, argv + argc);
    try {
        loadGameData();
        const QByteArray bytes = SaveFile::read(QString::fromStdString(args.at(0)));
        const QByteArray text = SaveFile::unpack(bytes);
        Engine::Json save = SaveFile::parse(text);
        const std::string &command = args.at(1);
        Engine::Status status = Engine::Status::Success;

        if (command == "roundtrip") {
            const QByteArray dumped = QByteArray::fromStdString(save.dump());
            std::cout << (dumped == text ? "text same" : "text differs") << ", " << (SaveFile::pack(dumped) == bytes ? "file same" : "file differs") << '\n';
            return 0;
        }
        if (command == "cheats") {
            for (const std::string &name : Engine::cheatNames()) {
                std::cout << name << '\n';
            }
            return 0;
        }
        if (command == "cheat") {
            status = Engine::applyCheat(save, args.at(2));
        } else if (command == "zone") {
            const std::string &mode = args.at(3);
            status = Engine::zoneTo(save,
                                    args.at(2),
                                    mode != "force",
                                    mode == "force"        ? Engine::SoftReqs::Apply
                                        : mode == "ignore" ? Engine::SoftReqs::Ignore
                                                           : Engine::SoftReqs::Check);
        } else if (command == "add" || command == "force-add") {
            status = Engine::addTool(save, args.at(2), command == "force-add");
        } else if (command == "remove") {
            status = Engine::removeTool(save, args.at(2));
        } else if (command == "journal") {
            Engine::updateJournal(save, args.at(2) == "1", args.at(3) == "1");
        }
        std::cout << Engine::statusName(status) << '\n';
        if (status == Engine::Status::Success) {
            std::cout << save.dump() << '\n';
        }
    } catch (const std::exception &error) {
        std::cout << "error " << error.what() << '\n';
        return 1;
    }
    return 0;
}
