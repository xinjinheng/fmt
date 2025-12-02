#define FMT_ENABLE_ENHANCED_ERRORS 1
#include <fmt/format.h>
#include <gtest/gtest.h>

TEST(enhanced_errors_test, format_invalid_type_error) {
  try {
    fmt::format("{:s}", 42);
    FAIL() << "Expected format_invalid_type_error";
  } catch (const fmt::format_invalid_type_error& e) {
    EXPECT_EQ(e.position(), 2);
    EXPECT_EQ(e.expected_type(), "string");
    EXPECT_EQ(e.actual_type(), "int");
    EXPECT_NE(std::string(e.what()), std::string::npos);
  }
}

TEST(enhanced_errors_test, format_out_of_memory_error) {
  try {
    fmt::memory_buffer buf;
    // Try to allocate a huge buffer
    buf.try_reserve(std::numeric_limits<size_t>::max());
    FAIL() << "Expected format_out_of_memory_error";
  } catch (const fmt::format_out_of_memory_error& e) {
    EXPECT_EQ(e.requested_size(), std::numeric_limits<size_t>::max());
    EXPECT_NE(std::string(e.what()), std::string::npos);
  }
}

TEST(enhanced_errors_test, format_invalid_specifier_error) {
  try {
    fmt::format("{:z}", 42);
    FAIL() << "Expected format_invalid_specifier_error";
  } catch (const fmt::format_invalid_specifier_error& e) {
    EXPECT_EQ(e.position(), 2);
    EXPECT_EQ(e.specifier(), "z");
    EXPECT_NE(std::string(e.what()), std::string::npos);
  }
}

TEST(enhanced_errors_test, format_argument_error) {
  try {
    fmt::format("{unknown}", 42);
    FAIL() << "Expected format_argument_error";
  } catch (const fmt::format_argument_error& e) {
    EXPECT_EQ(e.position(), 1);
    EXPECT_EQ(e.arg_name(), "unknown");
    EXPECT_NE(std::string(e.what()), std::string::npos);
  }
}

TEST(enhanced_errors_test, format_try_basic) {
  std::string result = fmt::format_try("Hello, {:s}", 42);
  EXPECT_NE(result.find("<fmt-error:"), std::string::npos);
}

TEST(enhanced_errors_test, format_try_with_custom_replacer) {
  auto replacer = [](const fmt::format_error& err) {
    return std::string("[error]");
  };
  std::string result = fmt::format_try("Hello, {:s}", 42, nullptr, replacer);
  EXPECT_EQ(result, "Hello, [error]");
}

TEST(enhanced_errors_test, format_try_with_handler_abort) {
  auto handler = [](const fmt::format_error& err, size_t arg_index) {
    return false; // Abort on error
  };
  try {
    fmt::format_try("Hello, {:s}", 42, handler);
    FAIL() << "Expected format_error";
  } catch (const fmt::format_error& e) {
    // Expected
  }
}

TEST(enhanced_errors_test, format_try_with_handler_continue) {
  bool handler_called = false;
  auto handler = [&handler_called](const fmt::format_error& err, size_t arg_index) {
    handler_called = true;
    return true; // Continue on error
  };
  std::string result = fmt::format_try("Hello, {:s}", 42, handler);
  EXPECT_TRUE(handler_called);
  EXPECT_NE(result.find("<fmt-error:"), std::string::npos);
}

TEST(enhanced_errors_test, format_to_try_basic) {
  fmt::memory_buffer buf;
  fmt::format_to_try(buf, "Hello, {:s}", 42);
  std::string result = fmt::to_string(buf);
  EXPECT_NE(result.find("<fmt-error:"), std::string::npos);
}

TEST(enhanced_errors_test, exception_to_string) {
  fmt::format_invalid_type_error err(7, "string", "int");
  EXPECT_EQ(err.to_string(), "invalid type at position 7: expected string, got int");
  
  fmt::format_out_of_memory_error err2(1024);
  EXPECT_EQ(err2.to_string(), "out of memory: failed to allocate 1024 bytes");
  
  fmt::format_invalid_specifier_error err3(2, "z", "invalid type specifier");
  EXPECT_EQ(err3.to_string(), "invalid format specifier 'z' at position 2: invalid type specifier");
  
  fmt::format_argument_error err4(1, "unknown", "argument not found");
  EXPECT_EQ(err4.to_string(), "argument not found at position 1 for argument 'unknown'");
}
