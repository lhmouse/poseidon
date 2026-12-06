// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../poseidon/base/uuid.hpp"
#include <set>
using namespace ::poseidon;

int
main()
  {
    UUID tid;
    POSEIDON_TEST_CHECK(tid == UUID());
    POSEIDON_TEST_CHECK(tid == uuid_min);
    POSEIDON_TEST_CHECK(tid <= uuid_min);
    POSEIDON_TEST_CHECK(tid >= uuid_min);
    POSEIDON_TEST_CHECK(tid != uuid_max);
    POSEIDON_TEST_CHECK(tid < uuid_max);
    POSEIDON_TEST_CHECK(tid <= uuid_max);
    POSEIDON_TEST_CHECK(uuid_max > tid);
    POSEIDON_TEST_CHECK(uuid_max >= tid);

    POSEIDON_TEST_CHECK(tid.parse("") == 0);
    POSEIDON_TEST_CHECK(tid.parse("ef8a3765-a4f4-4d24-9c72-ee61d7b1253.") == 0);
    POSEIDON_TEST_CHECK_CATCH(UUID("ef8a3765-a4f4-4d24-9c72-ee61d7b1253."));

    char uuid_dstr[64];
    ::memset(uuid_dstr, '*', sizeof(uuid_dstr));
    POSEIDON_TEST_CHECK(tid.parse("EF8A3765-A4F4-4D24-9C72-EE61D7B1253D") == 36);
    POSEIDON_TEST_CHECK(tid == POSEIDON_UUID(ef8a3765,a4f4,4d24,9c72,ee61d7b1253d));
    tid.print_partial(uuid_dstr);
    POSEIDON_TEST_CHECK(::strcmp(uuid_dstr, "ef8a3765-a4f4-4d24-9c72-ee61d7b1253d") == 0);

    UUID t1 = random_uuid_v7();
    t1.print_partial(uuid_dstr);
    ::fprintf(stderr, "t1 = %s\n", uuid_dstr);
    POSEIDON_TEST_CHECK(uuid_min < t1);
    POSEIDON_TEST_CHECK(uuid_max > t1);

    UUID t2 = random_uuid_v7();
    t2.print_partial(uuid_dstr);
    ::fprintf(stderr, "t2 = %s\n", uuid_dstr);
    POSEIDON_TEST_CHECK(t2 > t1);
    POSEIDON_TEST_CHECK(uuid_min < t2);
    POSEIDON_TEST_CHECK(uuid_max > t2);

    UUID t3 = random_uuid_v7();
    t3.print_partial(uuid_dstr);
    ::fprintf(stderr, "t3 = %s\n", uuid_dstr);
    POSEIDON_TEST_CHECK(t3 > t2);
    POSEIDON_TEST_CHECK(uuid_min < t3);
    POSEIDON_TEST_CHECK(uuid_max > t3);

    POSEIDON_TEST_CHECK(t1.parse("2F6F4C9A-4CFF-4DBE-A483-9E9AE3A1AA63") == 36);
    POSEIDON_TEST_CHECK(t2.parse("2F6F4C9A-4D01-4DBE-82DE-030869CBE90C") == 36);
    POSEIDON_TEST_CHECK(t1 < t2);

    POSEIDON_TEST_CHECK(t1.parse("00010002-0003-0004-0005-000600070008") == 36);
    POSEIDON_TEST_CHECK(UUID::hash()(t1) == (size_t) 0xE000C0014001000);

    // Check version-4 UUIDs. The version shall be 4 and the variant shall be
    // `10xx`. They shall be unique, and have valid textual forms.
    ::std::set<UUID> v4_set;
    for(size_t k = 0;  k != 1000;  ++k) {
      UUID t4 = random_uuid_v4();
      POSEIDON_TEST_CHECK((t4.as_array()[6] >> 4) == 4);
      POSEIDON_TEST_CHECK((t4.as_array()[8] >> 6) == 2);
      POSEIDON_TEST_CHECK(v4_set.emplace(t4).second);
    }

    UUID t4 = random_uuid_v4();
    t4.print_partial(uuid_dstr);
    ::fprintf(stderr, "t4 = %s\n", uuid_dstr);
    POSEIDON_TEST_CHECK(t4.parse(uuid_dstr) == 36);
  }
