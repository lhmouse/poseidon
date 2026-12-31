// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../poseidon/http/http_value.hpp"
using namespace ::poseidon;

int
main()
  {
    HTTP_Value hval;
    POSEIDON_TEST_CHECK(hval.is_null());
    POSEIDON_TEST_CHECK(hval.to_string() == "");

    hval = 42.5;
    POSEIDON_TEST_CHECK(hval.is_double());
    POSEIDON_TEST_CHECK(hval.as_double() == 42.5);
    POSEIDON_TEST_CHECK(hval.to_string() == "42.5");

    hval = &"meow";
    POSEIDON_TEST_CHECK(hval.as_string() == "meow");
    POSEIDON_TEST_CHECK(hval.to_string() == "meow");

    hval = system_clock::from_time_t(1469118411);
    POSEIDON_TEST_CHECK(hval.is_datetime());
    POSEIDON_TEST_CHECK(hval.as_system_time() == system_clock::from_time_t(1469118411));
    POSEIDON_TEST_CHECK(hval.to_string() == "Thu, 21 Jul 2016 16:26:51 GMT");

    hval = true;
    POSEIDON_TEST_CHECK(hval.is_boolean());
    POSEIDON_TEST_CHECK(hval.as_boolean() == true);
    POSEIDON_TEST_CHECK(hval.to_string() == "?1");

    hval = false;
    POSEIDON_TEST_CHECK(hval.is_boolean());
    POSEIDON_TEST_CHECK(hval.as_boolean() == false);
    POSEIDON_TEST_CHECK(hval.to_string() == "?0");

    hval = 42;
    POSEIDON_TEST_CHECK(!hval.is_boolean());
    POSEIDON_TEST_CHECK_CATCH(hval.as_boolean());

    hval.clear();
    POSEIDON_TEST_CHECK(hval.is_null());
    POSEIDON_TEST_CHECK(hval.to_string() == "");

    hval = &"hello\r\n\tworld";
    POSEIDON_TEST_CHECK(hval.to_string() == "\"hello world\"");

    hval = &"with,comma";
    POSEIDON_TEST_CHECK(hval.to_string() == "\"with,comma\"");

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse("http-token mumble") == 10);
    POSEIDON_TEST_CHECK(hval.as_string() == "http-token");

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse("\"escaped string\" mumble") == 16);
    POSEIDON_TEST_CHECK(hval.as_string() == "escaped string");

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse("\"a,b\" mumble") == 5);
    POSEIDON_TEST_CHECK(hval.is_string());
    POSEIDON_TEST_CHECK(hval.as_string() == "a,b");
    POSEIDON_TEST_CHECK(hval.to_string() == "\"a,b\"");

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse("1.5 mumble") == 3);
    POSEIDON_TEST_CHECK(hval.as_string() == "1.5");
    POSEIDON_TEST_CHECK(hval.is_double());
    POSEIDON_TEST_CHECK(hval.as_double() == 1.5);

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse("1.5z mumble") == 4);
    POSEIDON_TEST_CHECK(hval.as_string() == "1.5z");

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse("Thu, 21 Jul 2016 16:26:51 GMT mumble") == 29);
    POSEIDON_TEST_CHECK(hval.is_datetime());
    POSEIDON_TEST_CHECK(hval.as_system_time() == system_clock::from_time_t(1469118411));
    POSEIDON_TEST_CHECK(hval.is_string());
    POSEIDON_TEST_CHECK(hval.as_string() == "Thu, 21 Jul 2016 16:26:51 GMT");
    POSEIDON_TEST_CHECK(hval.to_string() == "Thu, 21 Jul 2016 16:26:51 GMT");

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse("Thu, 21 Jul 2016 16:26:51| GMT mumble") == 3);
    POSEIDON_TEST_CHECK(hval.as_string() == "Thu");

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse("@1659578233 mumble") == 11);
    POSEIDON_TEST_CHECK(hval.is_string());
    POSEIDON_TEST_CHECK(hval.as_string() == "@1659578233");
    POSEIDON_TEST_CHECK(hval.is_datetime());
    POSEIDON_TEST_CHECK(hval.as_system_time() == system_clock::from_time_t(1659578233));
    POSEIDON_TEST_CHECK(hval.to_string() == "@1659578233");

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse("@0 mumble") == 2);
    POSEIDON_TEST_CHECK(hval.is_datetime());
    POSEIDON_TEST_CHECK(hval.as_system_time() == system_clock::from_time_t(0));
    POSEIDON_TEST_CHECK(hval.to_string() == "@0");

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse("@ mumble") == 1);
    POSEIDON_TEST_CHECK(hval.as_string() == "@");
    POSEIDON_TEST_CHECK(!hval.is_datetime());

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse("@1659578233z mumble") == 12);
    POSEIDON_TEST_CHECK(hval.as_string() == "@1659578233z");
    POSEIDON_TEST_CHECK(!hval.is_datetime());

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse("?1 mumble") == 2);
    POSEIDON_TEST_CHECK(hval.is_string());
    POSEIDON_TEST_CHECK(hval.as_string() == "?1");
    POSEIDON_TEST_CHECK(hval.is_boolean());
    POSEIDON_TEST_CHECK(hval.as_boolean() == true);
    POSEIDON_TEST_CHECK(hval.to_string() == "?1");

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse("?0 mumble") == 2);
    POSEIDON_TEST_CHECK(hval.is_string());
    POSEIDON_TEST_CHECK(hval.as_string() == "?0");
    POSEIDON_TEST_CHECK(hval.is_boolean());
    POSEIDON_TEST_CHECK(hval.as_boolean() == false);
    POSEIDON_TEST_CHECK(hval.to_string() == "?0");

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse("?2 mumble") == 2);
    POSEIDON_TEST_CHECK(hval.as_string() == "?2");
    POSEIDON_TEST_CHECK(!hval.is_boolean());

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse("\"?1\" mumble") == 4);
    POSEIDON_TEST_CHECK(hval.as_string() == "?1");
    POSEIDON_TEST_CHECK(!hval.is_boolean());

    hval.clear();
    POSEIDON_TEST_CHECK(hval.parse(" mumble") == 0);
  }
