"""The steps of what the library hands to a case: the consumer's programs helpers and checks are built once a run and asked
from outside, by their command line, their environment and what they write."""
import os
import re
import subprocess

import pytest
from pytest_bdd import given, parsers, then, when
from vigine_teststeps import network

WAIT = 300
CHECKS = "checks.cpp"


@pytest.fixture(scope="session")
def built_once():
    return {}


@given("the consumer with the helpers and the checks is built against an install of this build")
def helpers_are_built(world, built_once, build_the_consumer, tmp_path_factory):
    if "build" not in built_once:
        build_the_consumer(built_once, tmp_path_factory.mktemp("helpers"), ["-DCONSUMER_HELPERS=ON"])
    world["build"] = built_once["build"]


def program(world, name):
    found = next((world["build"] / file for file in (name, f"{name}.exe") if (world["build"] / file).is_file()), None)
    assert found, f"no program {name} in {world['build']}"
    return str(found)


def asked(world, name, words=(), **environment):
    done = subprocess.run([program(world, name), *words], capture_output=True, text=True, encoding="utf-8",
                          timeout=WAIT, check=False, env=network.environment_beside(**environment))
    world["code"], world["output"], world["error"] = done.returncode, done.stdout, done.stderr


def told(world):
    return f"it ended with {world['code']} and wrote:\n{world['output']}\n{world['error']}"


@when(parsers.parse("{count:d} programs of the consumer ask for scratch paths at the same time"))
def programs_ask_for_paths(world, tmp_path, count):
    world["scratch"] = tmp_path / "scratch"
    world["scratch"].mkdir()
    here = {name: str(world["scratch"]) for name in ("TMPDIR", "TMP", "TEMP")}
    running = [subprocess.Popen([program(world, "consumer_helpers"), "--gtest_filter=Scratch.IsTold"],
                                stdout=subprocess.PIPE, text=True, encoding="utf-8", env=network.environment_beside(**here))
               for _ in range(count)]
    world["output"] = "".join(one.communicate(timeout=WAIT)[0] for one in running)
    world["paths"] = re.findall(r"^scratch (?:without an extension )?(/.+|[A-Za-z]:.+)$", world["output"], re.MULTILINE)


@then(parsers.parse("each of the {count:d} paths lies in the temporary folder and is given once"))
def paths_are_given_once(world, count):
    paths = world["paths"]
    assert len(paths) == count == len(set(paths)), f"{len(paths)} paths, {len(set(paths))} of them different: {paths}"
    elsewhere = [one for one in paths if os.path.realpath(os.path.dirname(one)) != os.path.realpath(world["scratch"])]
    assert not elsewhere, f"these lie outside {world['scratch']}: {elsewhere}"


@then(parsers.parse('the paths asked for as "{named}" end with "{ending}", and those asked for as "{bare}" have no extension'))
def paths_keep_their_extension(world, named, ending, bare):
    with_ending = re.findall(r"^scratch (?!without)(.+)$", world["output"], re.MULTILINE)
    without = re.findall(r"^scratch without an extension (.+)$", world["output"], re.MULTILINE)
    assert with_ending and all(one.endswith(ending) for one in with_ending), with_ending
    assert without and not any(os.path.splitext(one)[1] for one in without), without
    stems = (os.path.splitext(named)[0], bare)
    assert all(os.path.basename(one).startswith(stems) for one in with_ending + without), world["paths"]


@then("the temporary folder is empty")
def nothing_was_created(world):
    assert not list(world["scratch"].iterdir()), list(world["scratch"].iterdir())


@when(parsers.re(r'the case "(?P<name>[^"]+)" of the consumer is run(?: with the seed (?P<seed>\d+))?'))
def case_is_run(world, name, seed):
    asked(world, "consumer_helpers", [f"--gtest_filter={name}", *([f"--gtest_random_seed={seed}"] if seed else [])])
    assert world["code"] == 0, told(world)


@then(parsers.re(r'the program has written "(?P<words>[^"]+)"'))
def program_has_written(world, words):
    assert words in world["output"].splitlines(), told(world)


@then(parsers.parse('the program has written "{words}" nowhere'))
def program_has_not_written(world, words):
    assert words not in world["output"] + world["error"], told(world)


@then("each case that was run has told the name it is listed by")
def case_told_its_name(world):
    runs = re.findall(r"^\[ RUN +\] \S+?\.(\S+)\nmy name is (.*)$", world["output"], re.MULTILINE)
    assert len(runs) == 5 and all(listed == said for listed, said in runs), told(world)


@then(parsers.parse("the cases got a seed between {low:d} and {high:d}"))
def a_seed_of_its_own(world, low, high):
    seeds = [int(one) for one in re.findall(r"^seed (-?\d+)$", world["output"], re.MULTILINE)]
    assert len(seeds) == 1 and low <= seeds[0] <= high, told(world)


@when(parsers.parse('ctest runs "{name}" of the consumer'))
def ctest_runs_one(world, name, ctest_of_the_build):
    world["code"], world["output"] = ctest_of_the_build(world["build"], ["-V", "-R", re.escape(name)])
    world["error"] = ""


@then(parsers.parse('ctest tells "{name}" as skipped, for "{reason}", and the run has passed'))
def ctest_tells_skipped(world, name, reason):
    assert world["code"] == 0 and re.search(rf"{re.escape(name)} \.*\*\*\*Skipped", world["output"]), told(world)
    assert reason in world["output"], told(world)


@then(parsers.parse('the case has not gone on after "{reason}"'))
def case_ended_there(world, reason):
    assert reason in world["output"] and "went on after the skip" not in world["output"], told(world)


@when("every check of the consumer is run")
def checks_are_run(world):
    asked(world, "consumer_checks")
    assert world["code"] == 1, told(world)
    parts = re.split(r"^\[ RUN +\] (\S+)$", world["output"], flags=re.MULTILINE)
    world["cases"] = dict(zip(parts[1::2], parts[2::2]))


def ended(world, name):
    """How a case ended, and what stands between its start and its end."""
    text = world["cases"].get(name, "")
    end = re.search(rf"^\[ +(OK|FAILED) +\] {re.escape(name)}\b", text, re.MULTILINE)
    assert end, f"{name} did not run to an end:\n{text}"
    return end.group(1), text[:end.start()]


def failed_at_its_line(world, name, words):
    result, said = ended(world, name)
    assert result == "FAILED" and re.search(rf"{re.escape(CHECKS)}[:(]\d+", said) and words in said, f"{name}: {result}\n{said}"
    return "went on" in said


@then("these checks write nothing when they hold, fail their case with their line when they do not, and only the assertion ends the case")
def checks_do_their_work(world, datatable):
    for check, says in datatable[1:]:
        for held in (f"HeldExpected.{check}_", f"HeldAsserted.{check}_"):
            assert ended(world, held) == ("OK", "\nwent on\n"), f"{held}: {ended(world, held)}"
        assert failed_at_its_line(world, f"Expected.{check}_", says), f"{check}: the case ended at an expectation"
        assert not failed_at_its_line(world, f"Asserted.{check}_", says), f"{check}: the case went on after an assertion"


@then(parsers.re(r'"(?P<name>[^"]+)" has failed with "(?P<words>[^"]+)" and (?P<how>gone on|ended there)'))
def case_has_failed(world, name, words, how):
    result, said = ended(world, name)
    assert result == "FAILED" and words in said and ("went on" in said) == (how == "gone on"), f"{name}: {result}\n{said}"


@then(parsers.parse('"{name}" has passed'))
def case_has_passed(world, name):
    assert ended(world, name)[0] == "OK", world["cases"][name]


def listed(world):
    """The cases by the program's own list: a suite stands at the margin, its cases under it."""
    asked(world, "consumer_helpers", ["--gtest_list_tests"])
    cases, suite = [], ""
    for line in world["output"].splitlines():
        words = line.split("#")[0].rstrip()
        if words.startswith("  "):
            cases.append(suite + words.strip())
        elif words.endswith("."):
            suite = words
    return cases


@when("the consumer's program is asked for the list of its cases")
def list_is_asked(world):
    world["listed"] = listed(world)


@then(parsers.parse('the cases of the suites of values are "{names}"'))
def cases_of_values(world, names):
    found = [one for one in world["listed"] if "/Shelf." in one]
    assert found == names.split(", "), found


@when(parsers.re(r"the consumer's program runs with (?P<words>GTEST_.+) in its environment"))
def runs_with_words(world, words):
    world["listed"] = listed(world)
    asked(world, "consumer_helpers", **dict(one.split("=") for one in re.findall(r"GTEST_\w+=\w+", words)))
    assert world["code"] == 0, told(world)


@then(parsers.parse('its cases have run in the order they are listed in, without colours and without "{disabled}"'))
def runs_as_without_them(world, disabled):
    assert "\x1b" not in world["output"], told(world)
    run = re.findall(r"^\[ RUN +\] (\S+)$", world["output"], re.MULTILINE)
    assert disabled in world["listed"], world["listed"]
    assert run == [one for one in world["listed"] if one != disabled], f"{run} of {world['listed']}"


@when("the consumer's program runs with its results asked into a folder that is not there")
def results_into_nowhere(world, tmp_path):
    world["missing"] = tmp_path / "not there"
    asked(world, "consumer_helpers", VIGINE_UNITTEST_RESULTS=str(world["missing"]))


@then(parsers.parse("it ends with {code:d}, names that folder and has run no case"))
def refuses_the_folder(world, code):
    assert world["code"] == code and str(world["missing"]) in world["error"] and "[ RUN" not in world["output"], told(world)


@when("the cases of the basket are run, the third of which fails")
def basket_is_run(world):
    asked(world, "consumer_checks", ["--gtest_filter=Basket.*"])
    assert world["code"] == 1 and "the third gives up" in world["output"], told(world)


@then(parsers.parse("each of the {count:d} cases has written these lines and no other of the basket"))
def each_wrote(world, count, datatable):
    cases = re.findall(r"^\[ RUN +\] Basket\.\S+\n(.*?)^\[ +(?:OK|FAILED) +\]", world["output"], re.MULTILINE | re.DOTALL)
    wrote = [[line for line in one.splitlines() if "basket" in line] for one in cases]
    assert wrote == [[row[0] for row in datatable]] * count, told(world)


@given(parsers.parse('the library of the consumer lies in the folder "{folder}" of its build'))
def library_lies_in(world, folder):
    beside = [file.name for file in (world["build"] / folder).iterdir()] if (world["build"] / folder).is_dir() else []
    assert any("neighbour" in name for name in beside), f"in {folder} lie {beside}"


@when(parsers.parse('the program "{name}" is started by itself'))
def started_by_itself(world, name):
    asked(world, name)


@then(parsers.parse('the run has passed, and its case has written "{words}"'))
def passed_and_wrote(world, words):
    assert world["code"] == 0 and words in world["output"], told(world)


@given(parsers.parse('a folder "{name}" with a file beside the temporary folder'))
def folder_beside(world, tmp_path, name):
    world["kept"] = tmp_path / name
    world["kept"].mkdir()
    (world["kept"] / "file.txt").write_text("kept", encoding="utf-8")


@when(parsers.parse('in a temporary folder of its own the consumer runs its case "{name}"'))
def case_in_its_own_temporary_folder(world, tmp_path, name):
    world["scratch"] = tmp_path / "scratch"
    world["scratch"].mkdir()
    here = {key: str(world["scratch"]) for key in ("TMPDIR", "TMP", "TEMP")}
    asked(world, "consumer_helpers", [f"--gtest_filter={name}"], CONSUMER_KEPT=str(world["kept"]), **here)
    assert world["code"] == 0, told(world)


@then(parsers.parse('the folder "{name}" still holds its file'))
def folder_beside_holds_its_file(world, name):
    assert (world["kept"] / "file.txt").read_text(encoding="utf-8") == "kept", name
