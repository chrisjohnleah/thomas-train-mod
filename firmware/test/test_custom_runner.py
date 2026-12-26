import re

import click

from platformio.public import TestCase, TestRunnerBase, TestStatus


class CustomTestRunner(TestRunnerBase):
    LINE_RE = re.compile(r"^\[(PASS|FAIL)\]\s+(.+?)\s*$")

    def on_testing_line_output(self, line):
        verbose = bool(self.options and self.options.verbose)
        if verbose:
            click.echo(line, nl=False)

        stripped = line.rstrip("\r\n")
        match = self.LINE_RE.match(stripped)
        if match:
            status_str, name = match.group(1), match.group(2)
            status = TestStatus.PASSED if status_str == "PASS" else TestStatus.FAILED
            tc = TestCase(name=name, status=status)
            self.test_suite.add_case(tc)
            if not verbose:
                click.echo(tc.humanize())
        elif not verbose and stripped.startswith("  "):
            click.echo(stripped)
