#include <cassert>
#include <iostream>
#include <string>
#include "../src/WebUi.h"
int main() {
    std::string html = webui::indexHtml();
    assert(html.find("<!DOCTYPE html>") != std::string::npos);
    assert(html.find("/expenses") != std::string::npos);
    assert(html.find("/summary") != std::string::npos);
    assert(html.find("<form") != std::string::npos);
    std::cout << "web_ui_test passed\n";
    return 0;
}
