#include "doctest.h"

#include "nursesolver/parser.hpp"

using namespace nursesolver;

namespace {

const char* kInstance = R"(# comment
SECTION_HORIZON
14

SECTION_SHIFTS
D,480,
N,480,D

SECTION_STAFF
A,D=10|N=4,4320,3360,5,2,2,1

SECTION_DAYS_OFF
A,0,3

SECTION_SHIFT_ON_REQUESTS
A,2,D,2

SECTION_SHIFT_OFF_REQUESTS
A,5,N,3

SECTION_COVER
0,D,5,100,1
0,N,2,100,1
)";

}  // namespace

TEST_CASE("parser reads all sections of a Curtois instance") {
    const Instance in = parseInstanceText(kInstance);

    CHECK(in.horizonDays == 14);
    CHECK(in.numShifts() == 2);
    CHECK(in.numEmployees() == 1);

    CHECK(in.shifts[0].id == "D");
    CHECK(in.shifts[1].id == "N");
    // N forbids D on the following day.
    REQUIRE(in.shifts[1].cannotFollow.size() == 1);
    CHECK(in.shifts[1].cannotFollow[0] == 0);

    const Employee& a = in.employees[0];
    CHECK(a.id == "A");
    CHECK(a.maxShifts[0] == 10);
    CHECK(a.maxShifts[1] == 4);
    CHECK(a.maxTotalMinutes == 4320);
    CHECK(a.minTotalMinutes == 3360);
    CHECK(a.maxConsecutiveShifts == 5);
    CHECK(a.minConsecutiveShifts == 2);
    CHECK(a.minConsecutiveDaysOff == 2);
    CHECK(a.maxWeekends == 1);
    CHECK(a.dayOff[0] == 1);
    CHECK(a.dayOff[3] == 1);
    CHECK(a.dayOff[1] == 0);

    REQUIRE(in.shiftOn.size() == 1);
    CHECK(in.shiftOn[0].day == 2);
    CHECK(in.shiftOn[0].shift == 0);
    CHECK(in.shiftOn[0].weight == 2);

    REQUIRE(in.shiftOff.size() == 1);
    CHECK(in.shiftOff[0].day == 5);
    CHECK(in.shiftOff[0].shift == 1);
    CHECK(in.shiftOff[0].weight == 3);

    CHECK(in.coverAt(0, 0).requirement == 5);
    CHECK(in.coverAt(0, 0).weightUnder == 100);
    CHECK(in.coverAt(0, 1).requirement == 2);
}

TEST_CASE("parser rejects malformed input") {
    CHECK_THROWS_AS(parseInstanceText("SECTION_SHIFTS\nD,480,\n"), ParseError);
}
