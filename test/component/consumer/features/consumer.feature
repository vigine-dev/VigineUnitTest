# What the repositories above ask of VigineUnitTest. The steps are those of
# test/component/consumer/conftest.py; the consumer is test/component/consumer/program.
Feature: A repository above writes its tests with our interface

  @Req:REQ_UNIT_uses_001 @TC:UNIT_uses_0001
  Scenario: A consumer's test program is built against the install and its cases are listed to ctest one by one
    Given the consumer is built against an install of this build
    When ctest runs the consumer's tests
    Then ctest names "Consumer.Plain", "Scratch.NamesAPathWithItsExtension" and "Numbers/Even.IsEven"
    And every test ctest ran has passed
    And the XML results lie in the consumer's build folder

  @Req:REQ_UNIT_uses_002 @TC:UNIT_uses_0002
  Scenario: A consumer's program with a main of its own runs its tests after it prepared itself
    Given the consumer is built against an install of this build
    When ctest runs the consumer's tests
    Then ctest names "OwnMain.RunsAfterTheProgramPreparedItself"
    And every test ctest ran has passed

  @Req:REQ_UNIT_uses_003 @TC:UNIT_uses_0003
  Scenario: A failing case is reported by its name and fails the program
    Given the consumer is built against an install of this build
    When the failing program of the consumer is run
    Then it ends with a failure and names "Consumer.FailsOnPurpose"

  @Req:REQ_UNIT_uses_004 @TC:UNIT_uses_0004
  Scenario: A consumer's program that needs 8 seconds to list its cases is listed and run
    Given the consumer with a program that lists its cases for 8 seconds is built against an install of this build
    When ctest runs the consumer's tests
    Then ctest names "SlowListing.IsListedAllTheSame"
    And every test ctest ran has passed
    And ctest gives every program of the consumer 60 seconds to list its cases

  @Req:REQ_UNIT_uses_017 @TC:UNIT_uses_0019 @DefectOn:windows:llvm-windows-no-address-sanitizer-for-the-debug-runtime
  Scenario: A consumer asked for the address sanitizer carries it
    Given the consumer is built with the sanitizer "asan" against an install of this build
    When the failing program of the consumer is asked for the options of the address sanitizer
    Then the address sanitizer of the program lists them
