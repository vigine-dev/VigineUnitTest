# What the library hands to a case of a repository above. The steps are those of test/component/consumer/helpersteps.py;
# the programs are helpers.cpp and checks.cpp of test/component/consumer/program.
Feature: A repository above is helped by our interface to write its cases

  Background:
    Given the consumer with the helpers and the checks is built against an install of this build

  @Req:REQ_UNIT_uses_005 @TC:UNIT_uses_0005
  Scenario: A scratch path is given to one asking only and nothing is created there
    When 6 programs of the consumer ask for scratch paths at the same time
    Then each of the 18 paths lies in the temporary folder and is given once
    And the paths asked for as "store.json" end with ".json", and those asked for as "store" have no extension
    And the temporary folder is empty

  @Req:REQ_UNIT_uses_006 @TC:UNIT_uses_0006
  Scenario: Captured words come to the case and not to the output
    When the case "Output.IsCaptured" of the consumer is run
    Then the program has written "letters captured: 20 and 26"
    And the program has written "written after the capture"
    And the program has written "kept from" nowhere

  @Req:REQ_UNIT_uses_007 @TC:UNIT_uses_0007
  Scenario: A case knows the name it is listed by
    When the case "*Shelf*" of the consumer is run
    Then the program has written "before the cases my name is []"
    And each case that was run has told the name it is listed by

  @Req:REQ_UNIT_uses_008 @TC:UNIT_uses_0008
  Scenario: The seed of the command line is the seed the cases get
    When the case "Seed.IsTold" of the consumer is run with the seed 1234
    Then the program has written "seed 1234"

  @Req:REQ_UNIT_uses_008 @TC:UNIT_uses_0009
  Scenario: A program started without a seed has one of its own
    When the case "Seed.IsTold" of the consumer is run
    Then the cases got a seed between 1 and 99999

  @Req:REQ_UNIT_uses_009 @TC:UNIT_uses_0010
  Scenario: A case that cannot be judged here is told as skipped
    When ctest runs "Ending.IsSkipped" of the consumer
    Then ctest tells "Ending.IsSkipped" as skipped, for "there is no lamp here", and the run has passed
    And the case has not gone on after "there is no lamp here"

  @Req:REQ_UNIT_uses_010 @TC:UNIT_uses_0011
  Scenario: A check that does not hold fails its case, and an assertion ends it
    When every check of the consumer is run
    Then these checks write nothing when they hold, fail their case with their line when they do not, and only the assertion ends the case
      | check            | it says                    |
      | TRUE             | 5 leaves one over          |
      | FALSE            | Actual: true               |
      | EQ               | Which is: 5                |
      | NE               | vs 4                       |
      | LT               | (5) < (5)                  |
      | LE               | (6) <= (5)                 |
      | GT               | (5) > (5)                  |
      | GE               | (5) >= (6)                 |
      | NEAR             | exceeds 0.5                |
      | FLOAT_EQ         | 0.31                       |
      | DOUBLE_EQ        | 0.31                       |
      | STREQ            | "shelf"                    |
      | STRNE            | "lamp"                     |
      | THROW            | throws nothing             |
      | NO_THROW         | refused                    |
      | NO_FATAL_FAILURE | given up                   |
      | DEATH            | shelf fell                 |

  @Req:REQ_UNIT_uses_010 @TC:UNIT_uses_0012
  Scenario: A case says itself that it failed
    When every check of the consumer is run
    Then "Said.ADD_FAILURE_" has failed with "said by the case" and gone on
    And "Said.FAIL_" has failed with "said by the case" and ended there
    And "Said.SUCCEED_" has passed

  @Req:REQ_UNIT_uses_011 @TC:UNIT_uses_0013
  Scenario: A case that throws fails and the next one is run
    When every check of the consumer is run
    Then "Thrown.IsAFailure" has failed with "refused" and ended there
    And "Thrown.TheNextCaseIsRunAllTheSame" has passed

  @Req:REQ_UNIT_uses_012 @TC:UNIT_uses_0014
  Scenario: A suite of values lists a case to each value
    When the consumer's program is asked for the list of its cases
    Then the cases of the suites of values are "Listed/Shelf.Holds/Shelf4, Listed/Shelf.Holds/Shelf9, Counted/Shelf.Holds/0, Counted/Shelf.Holds/1, Counted/Shelf.Holds/2"

  @Req:REQ_UNIT_uses_013 @TC:UNIT_uses_0015
  Scenario: Words of the environment change neither the order nor the choice of the cases
    When the consumer's program runs with GTEST_SHUFFLE=1, GTEST_RANDOM_SEED=77, GTEST_COLOR=yes and GTEST_ALSO_RUN_DISABLED_TESTS=1 in its environment
    Then its cases have run in the order they are listed in, without colours and without "Ending.DISABLED_IsSwitchedOff"

  @Req:REQ_UNIT_uses_014 @TC:UNIT_uses_0016
  Scenario: A folder of results that is not there is said before any case
    When the consumer's program runs with its results asked into a folder that is not there
    Then it ends with 2, names that folder and has run no case

  @Req:REQ_UNIT_uses_015 @TC:UNIT_uses_0017
  Scenario: Each case of a fixture has a fixture of its own, taken down also when the case fails
    When the cases of the basket are run, the third of which fails
    Then each of the 3 cases has written these lines and no other of the basket
      | a basket is set up       |
      | the basket holds 3       |
      | the basket is taken down |

  @Req:REQ_UNIT_uses_016 @TC:UNIT_uses_0018
  Scenario: A program of cases finds a library that was built into another folder
    Given the library of the consumer lies in the folder "next-door" of its build
    When ctest runs "Neighbour.IsFound" of the consumer
    Then the run has passed, and its case has written "the neighbour says 42"
    When the program "consumer_neighbour" is started by itself
    Then the run has passed, and its case has written "the neighbour says 42"

  @Req:REQ_UNIT_uses_018 @TC:UNIT_uses_0021
  Scenario: What a case made at its scratch paths is gone when its program ends
    Given a folder "kept" with a file beside the temporary folder
    When in a temporary folder of its own the consumer runs its case "Scratch.IsFilled"
    Then the program has written "filled 3"
    And the program has written "the kept folder is reached"
    And the temporary folder is empty
    And the folder "kept" still holds its file
