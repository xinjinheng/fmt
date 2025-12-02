// Formatting library for C++
//
// Copyright (c) 2012 - present, Victor Zverovich
// All rights reserved.
//
// For the license information refer to format.h.

#include "fmt/error.h"
#include "fmt/core.h"
#include "fmt/format.h"
#include "gtest/gtest.h"

// Test fixture for error handling tests
class ErrorHandlingTest : public ::testing::Test {
 protected:
  void SetUp() override {
    // Enable enhanced error handling
    fmt::enable_enhanced_errors();
  }
  
  void TearDown() override {
    // Disable enhanced error handling
    fmt::disable_enhanced_errors();
  }
};

// Test format_invalid_type_error
TEST_F(ErrorHandlingTest, FormatInvalidTypeError) {
  const char* fmt = "Hello, {}! The number is {}";
  
  // Create error context
  fmt::format_error_context ctx = fmt::create_invalid_type_context(
      fmt, 7, 0, "std::string", "int");
  
  // Create exception
  fmt::format_invalid_type_error error("Invalid type", ctx);
  
  // Test exception properties
  EXPECT_STREQ(error.what(), "Invalid type");
  
  // Test context information
  const auto* context = error.get_context();
  ASSERT_NE(context, nullptr);
  EXPECT_EQ(context->get_error_type(), fmt::format_error_context::error_type::invalid_type);
  EXPECT_EQ(context->get_format_string(), fmt);
  EXPECT_EQ(context->get_error_position(), 7);
  EXPECT_EQ(context->get_argument_index(), 0);
  EXPECT_STREQ(context->get_argument_type(), "std::string");
  EXPECT_STREQ(context->get_expected_type(), "int");
  
  // Test serialization
  std::string error_str = error.to_string();
  EXPECT_TRUE(error_str.find("Invalid type") != std::string::npos);
  EXPECT_TRUE(error_str.find("at position 7") != std::string::npos);
  EXPECT_TRUE(error_str.find("Argument 0") != std::string::npos);
  EXPECT_TRUE(error_str.find("type 'std::string'") != std::string::npos);
  EXPECT_TRUE(error_str.find("expected: 'int'") != std::string::npos);
}

// Test format_out_of_memory_error
TEST_F(ErrorHandlingTest, FormatOutOfMemoryError) {
  const char* fmt = "This is a long string that may cause memory issues: {}";
  
  // Create error context
  fmt::format_error_context ctx = fmt::create_out_of_memory_context(
      fmt, 50, 123);
  
  // Create exception
  fmt::format_out_of_memory_error error("Out of memory", ctx);
  
  // Test exception properties
  EXPECT_STREQ(error.what(), "Out of memory");
  
  // Test context information
  const auto* context = error.get_context();
  ASSERT_NE(context, nullptr);
  EXPECT_EQ(context->get_error_type(), fmt::format_error_context::error_type::out_of_memory);
  EXPECT_EQ(context->get_format_string(), fmt);
  EXPECT_EQ(context->get_error_position(), 50);
  EXPECT_EQ(context->get_error_code(), 123);
  
  // Test serialization
  std::string error_str = error.to_string();
  EXPECT_TRUE(error_str.find("Out of memory") != std::string::npos);
  EXPECT_TRUE(error_str.find("at position 50") != std::string::npos);
  EXPECT_TRUE(error_str.find("Error code: 123") != std::string::npos);
}

// Test format_invalid_specifier_error
TEST_F(ErrorHandlingTest, FormatInvalidSpecifierError) {
  const char* fmt = "Number: {0:X} {1:Y}";
  
  // Create error context
  fmt::format_error_context ctx = fmt::create_invalid_specifier_context(
      fmt, 10, 1);
  
  // Create exception
  fmt::format_invalid_specifier_error error("Invalid specifier", ctx);
  
  // Test exception properties
  EXPECT_STREQ(error.what(), "Invalid specifier");
  
  // Test context information
  const auto* context = error.get_context();
  ASSERT_NE(context, nullptr);
  EXPECT_EQ(context->get_error_type(), fmt::format_error_context::error_type::invalid_specifier);
  EXPECT_EQ(context->get_format_string(), fmt);
  EXPECT_EQ(context->get_error_position(), 10);
  EXPECT_EQ(context->get_argument_index(), 1);
  
  // Test serialization
  std::string error_str = error.to_string();
  EXPECT_TRUE(error_str.find("Invalid specifier") != std::string::npos);
  EXPECT_TRUE(error_str.find("at position 10") != std::string::npos);
  EXPECT_TRUE(error_str.find("Argument 1") != std::string::npos);
}

// Test format_argument_not_found_error
TEST_F(ErrorHandlingTest, FormatArgumentNotFoundError) {
  const char* fmt = "Hello, {name}! Age: {age}";
  
  // Create error context
  fmt::format_error_context ctx(fmt::format_error_context::error_type::argument_not_found);
  ctx.set_format_string(fmt, 7);
  
  // Create exception
  fmt::format_argument_not_found_error error("Argument not found", ctx);
  
  // Test exception properties
  EXPECT_STREQ(error.what(), "Argument not found");
  
  // Test context information
  const auto* context = error.get_context();
  ASSERT_NE(context, nullptr);
  EXPECT_EQ(context->get_error_type(), fmt::format_error_context::error_type::argument_not_found);
  EXPECT_EQ(context->get_format_string(), fmt);
  EXPECT_EQ(context->get_error_position(), 7);
  
  // Test serialization
  std::string error_str = error.to_string();
  EXPECT_TRUE(error_str.find("Argument not found") != std::string::npos);
  EXPECT_TRUE(error_str.find("at position 7") != std::string::npos);
}

// Test error recovery options
TEST_F(ErrorHandlingTest, ErrorRecoveryOptions) {
  // Test default options
  fmt::error_recovery_options options;
  EXPECT_EQ(options.recovery_strategy, fmt::error_recovery_options::strategy::abort);
  EXPECT_EQ(options.replacement_pattern, "<fmt-error: {}>");
  EXPECT_EQ(options.max_errors, 10);
  EXPECT_EQ(options.handler, nullptr);
  
  // Test custom options
  fmt::error_recovery_options custom_options;
  custom_options.recovery_strategy = fmt::error_recovery_options::strategy::replace;
  custom_options.replacement_pattern = "[ERROR: {}]";
  custom_options.max_errors = 5;
  
  EXPECT_EQ(custom_options.recovery_strategy, fmt::error_recovery_options::strategy::replace);
  EXPECT_EQ(custom_options.replacement_pattern, "[ERROR: {}]");
  EXPECT_EQ(custom_options.max_errors, 5);
}

// Test error recovery context
TEST_F(ErrorHandlingTest, ErrorRecoveryContext) {
  // Test abort strategy
  fmt::error_recovery_options abort_options;
  abort_options.recovery_strategy = fmt::error_recovery_options::strategy::abort;
  fmt::error_recovery_context abort_context(abort_options);
  
  EXPECT_FALSE(abort_context.can_recover());
  
  // Test skip strategy
  fmt::error_recovery_options skip_options;
  skip_options.recovery_strategy = fmt::error_recovery_options::strategy::skip;
  skip_options.max_errors = 3;
  fmt::error_recovery_context skip_context(skip_options);
  
  EXPECT_TRUE(skip_context.can_recover());
  
  // Test replace strategy
  fmt::error_recovery_options replace_options;
  replace_options.recovery_strategy = fmt::error_recovery_options::strategy::replace;
  replace_options.replacement_pattern = "[ERR: {}]";
  fmt::error_recovery_context replace_context(replace_options);
  
  EXPECT_TRUE(replace_context.can_recover());
  
  // Test error handling
  fmt::format_error_context ctx = fmt::create_invalid_type_context(
      "Test {}", 5, 0, "string", "int");
  fmt::format_invalid_type_error error("Invalid type", ctx);
  
  std::string replacement = replace_context.handle_error(error);
  EXPECT_TRUE(replacement.find("[ERR: Invalid type]") != std::string::npos);
  
  // Test error count
  EXPECT_EQ(replace_context.get_error_count(), 1);
}

// Test error context helper functions
TEST_F(ErrorHandlingTest, ErrorContextHelpers) {
  const char* fmt = "Format string with {0} and {1}";
  
  // Test create_invalid_type_context
  fmt::format_error_context ctx1 = fmt::create_invalid_type_context(
      fmt, 18, 0, "double", "int");
  
  EXPECT_EQ(ctx1.get_error_type(), fmt::format_error_context::error_type::invalid_type);
  EXPECT_EQ(ctx1.get_format_string(), fmt);
  EXPECT_EQ(ctx1.get_error_position(), 18);
  EXPECT_EQ(ctx1.get_argument_index(), 0);
  EXPECT_STREQ(ctx1.get_argument_type(), "double");
  EXPECT_STREQ(ctx1.get_expected_type(), "int");
  
  // Test create_out_of_memory_context
  fmt::format_error_context ctx2 = fmt::create_out_of_memory_context(
      fmt, 25, 456);
  
  EXPECT_EQ(ctx2.get_error_type(), fmt::format_error_context::error_type::out_of_memory);
  EXPECT_EQ(ctx2.get_format_string(), fmt);
  EXPECT_EQ(ctx2.get_error_position(), 25);
  EXPECT_EQ(ctx2.get_error_code(), 456);
  
  // Test create_invalid_specifier_context
  fmt::format_error_context ctx3 = fmt::create_invalid_specifier_context(
      fmt, 20, 1);
  
  EXPECT_EQ(ctx3.get_error_type(), fmt::format_error_context::error_type::invalid_specifier);
  EXPECT_EQ(ctx3.get_format_string(), fmt);
  EXPECT_EQ(ctx3.get_error_position(), 20);
  EXPECT_EQ(ctx3.get_argument_index(), 1);
}

// Test format_error_context serialization
TEST_F(ErrorHandlingTest, FormatErrorContextSerialization) {
  const char* fmt = "This is a test string with {0} and {1} placeholders";
  
  // Test context with full information
  fmt::format_error_context ctx(fmt::format_error_context::error_type::invalid_type);
  ctx.set_format_string(fmt, 25);
  ctx.set_argument_info(0, "std::string");
  ctx.set_expected_type("int");
  ctx.set_error_code(789);
  
  std::string info = ctx.get_context_info();
  
  // Check that all expected information is present
  EXPECT_TRUE(info.find("at position 25") != std::string::npos);
  EXPECT_TRUE(info.find("test string with {0} and {1} placeholders") != std::string::npos);
  EXPECT_TRUE(info.find("Argument 0") != std::string::npos);
  EXPECT_TRUE(info.find("type 'std::string'") != std::string::npos);
  EXPECT_TRUE(info.find("expected: 'int'") != std::string::npos);
  EXPECT_TRUE(info.find("Error code: 789") != std::string::npos);
  
  // Test context with minimal information
  fmt::format_error_context ctx2(fmt::format_error_context::error_type::out_of_memory);
  ctx2.set_format_string("Short {}", 6);
  
  std::string info2 = ctx2.get_context_info();
  EXPECT_TRUE(info2.find("at position 6") != std::string::npos);
  EXPECT_TRUE(info2.find("Short {}") != std::string::npos);
}

// Test enhanced_format_error base class
TEST_F(ErrorHandlingTest, EnhancedFormatError) {
  const char* fmt = "Base error test {}";
  
  // Create error context
  fmt::format_error_context ctx(fmt::format_error_context::error_type::unknown);
  ctx.set_format_string(fmt, 15);
  
  // Create exception
  fmt::enhanced_format_error error("Base error", ctx);
  
  // Test exception properties
  EXPECT_STREQ(error.what(), "Base error");
  
  // Test serialization
  std::string error_str = error.to_string();
  EXPECT_TRUE(error_str.find("Base error") != std::string::npos);
  EXPECT_TRUE(error_str.find("at position 15") != std::string::npos);
}

// Test error recovery in format_try
TEST_F(ErrorHandlingTest, FormatTryRecovery) {
  // Test skip strategy
  fmt::error_recovery_options options;
  options.recovery_strategy = fmt::error_recovery_options::strategy::skip;
  
  // This would normally throw an error, but with skip strategy it should recover
  std::string result = fmt::format_try(options, "Hello, {}", 42);
  
  // The result should be the formatted string (no error in this case)
  EXPECT_EQ(result, "Hello, 42");
  
  // Test replace strategy with invalid format
  options.recovery_strategy = fmt::error_recovery_options::strategy::replace;
  options.replacement_pattern = "[ERROR]";
  
  // This would normally throw an error for invalid format
  std::string result2 = fmt::format_try(options, "Hello, {invalid}", 42);
  
  // The result should contain the error replacement
  EXPECT_TRUE(result2.find("[ERROR]") != std::string::npos);
}

// Test error recovery in format_to_try
TEST_F(ErrorHandlingTest, FormatToTryRecovery) {
  fmt::memory_buffer buf;
  
  // Test skip strategy
  fmt::error_recovery_options options;
  options.recovery_strategy = fmt::error_recovery_options::strategy::skip;
  
  // This would normally throw an error, but with skip strategy it should recover
  fmt::format_to_try(buf, options, "Hello, {}", 42);
  
  // The result should be the formatted string (no error in this case)
  EXPECT_EQ(fmt::to_string(buf), "Hello, 42");
  
  // Test replace strategy with invalid format
  buf.clear();
  options.recovery_strategy = fmt::error_recovery_options::strategy::replace;
  options.replacement_pattern = "[ERROR]";
  
  // This would normally throw an error for invalid format
  fmt::format_to_try(buf, options, "Hello, {invalid}", 42);
  
  // The result should contain the error replacement
  EXPECT_TRUE(fmt::to_string(buf).find("[ERROR]") != std::string::npos);
}

// Test error recovery with custom handler
TEST_F(ErrorHandlingTest, ErrorRecoveryCustomHandler) {
  int error_count = 0;
  
  // Create custom handler
  fmt::error_recovery_options options;
  options.recovery_strategy = fmt::error_recovery_options::strategy::custom;
  options.handler = [&](const fmt::enhanced_format_error& error) {
    ++error_count;
    EXPECT_TRUE(std::string(error.what()).find("Invalid format") != std::string::npos);
  };
  
  // This would normally throw an error for invalid format
  std::string result = fmt::format_try(options, "Hello, {invalid}", 42);
  
  // The custom handler should have been called
  EXPECT_GT(error_count, 0);
  
  // The result should contain the error information
  EXPECT_TRUE(result.find("Invalid format") != std::string::npos);
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}