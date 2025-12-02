#include <fmt/format.h>
#include <fmt/error.h>
#include <iostream>
#include <string>

int main() {
    try {
        // 测试类型不匹配错误
        fmt::format("The number is {}", "not a number");
    } catch (const fmt::format_invalid_type_error& e) {
        std::cout << "Caught format_invalid_type_error: " << e.what() << std::endl;
        std::cout << "Error position: " << e.error_position() << std::endl;
        std::cout << "Expected type: " << e.expected_type() << std::endl;
        std::cout << "Actual type: " << e.actual_type() << std::endl;
    }

    try {
        // 测试无效格式说明符错误
        fmt::format("The number is {x}", 42);
    } catch (const fmt::format_invalid_specifier_error& e) {
        std::cout << "\nCaught format_invalid_specifier_error: " << e.what() << std::endl;
        std::cout << "Error position: " << e.error_position() << std::endl;
        std::cout << "Invalid specifier: " << e.invalid_specifier() << std::endl;
    }

    try {
        // 测试参数未找到错误
        fmt::format("The number is {0} and {1}", 42);
    } catch (const fmt::format_argument_not_found_error& e) {
        std::cout << "\nCaught format_argument_not_found_error: " << e.what() << std::endl;
        std::cout << "Error position: " << e.error_position() << std::endl;
        std::cout << "Missing argument index: " << e.missing_arg_index() << std::endl;
    }

    // 测试错误恢复机制
    std::cout << "\nTesting error recovery..." << std::endl;
    
    fmt::format_error_recovery recovery;
    recovery.set_replacement_text("<ERROR>");
    
    std::string result = fmt::format_try(recovery, "The number is {} and {}", 42);
    std::cout << "Result with recovery: " << result << std::endl;
    
    // 测试自定义错误替换策略
    recovery.set_replacement_callback([](const fmt::format_error& e) {
        return fmt::format("<ERR:{}>", e.what());
    });
    
    result = fmt::format_try(recovery, "The number is {} and {}", 42);
    std::cout << "Result with custom callback: " << result << std::endl;

    std::cout << "\nAll tests completed successfully!" << std::endl;
    return 0;
}