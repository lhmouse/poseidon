// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../poseidon/utils.hpp"
using namespace ::poseidon;

int
main()
  {
    try {
      POSEIDON_THROW((
          "test $1 $2 $$/end"),
          "exception:", 42);
    }
    catch(exception& e) {
      POSEIDON_TEST_CHECK(::std::strstr(e.what(),
          "test exception: 42 $/end") != nullptr);
    }

    POSEIDON_CHECK(1 + 1);
    POSEIDON_CHECK(true);

    auto leading_delimiter = explode(&",a");
    POSEIDON_TEST_CHECK(leading_delimiter.size() == 2);
    POSEIDON_TEST_CHECK(leading_delimiter[0].empty());
    POSEIDON_TEST_CHECK(leading_delimiter[1] == "a");

    auto whitespace_before_delimiter = explode(&" \t,a");
    POSEIDON_TEST_CHECK(whitespace_before_delimiter.size() == 2);
    POSEIDON_TEST_CHECK(whitespace_before_delimiter[0].empty());
    POSEIDON_TEST_CHECK(whitespace_before_delimiter[1] == "a");

    auto consecutive_delimiters = explode(&"a,,b");
    POSEIDON_TEST_CHECK(consecutive_delimiters.size() == 3);
    POSEIDON_TEST_CHECK(consecutive_delimiters[0] == "a");
    POSEIDON_TEST_CHECK(consecutive_delimiters[1].empty());
    POSEIDON_TEST_CHECK(consecutive_delimiters[2] == "b");

    try {
      POSEIDON_CHECK(0+0);
    }
    catch(exception& e) {
      POSEIDON_TEST_CHECK(::std::strstr(e.what(),
          "POSEIDON_CHECK: 0+0") != nullptr);
    }

    POSEIDON_CHECK(decode_and_canonicalize_uri_path("") == "/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/") == "/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/bb") == "/aa/bb");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa///bb") == "/aa/bb");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa//bb/") == "/aa/bb/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/./bb") == "/aa/bb");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/../bb") == "/bb");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/bb/.") == "/aa/bb/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/bb/..") == "/aa/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/bb/../..") == "/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/bb/../../") == "/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/bb/../../..") == "/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/bb/../../../") == "/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/%41") == "/aa/A");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/%41%2F") == "/aa/A/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/%41/%2F") == "/aa/A/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/%41/%2Fb") == "/aa/A/b");
  }
