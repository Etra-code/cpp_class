#include <iostream>
#include <fstream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "使用法: " << argv[0] << " 検索文字列 入力ファイル名" << std::endl;
        return 1;
    }

    std::string search_word = argv[1];
    std::string filename = argv[2];

    std::ifstream ifs(filename.c_str());
    if (!ifs) {
        std::cerr << "エラー: ファイルを開けませんでした。" << std::endl;
        return 1;
    }

    std::string line;
    while (std::getline(ifs, line)) {
        if (line.find(search_word) != std::string::npos) {
            std::cout << line << std::endl;
        }
    }

    ifs.close();

    return 0;
}