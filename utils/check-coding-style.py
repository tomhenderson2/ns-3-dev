#!/usr/bin/env python3

# Copyright (c) 2022 Eduardo Almeida.
#
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation;
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, write to the Free Software
# Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
#
# Author: Eduardo Almeida [@edalm] [INESC TEC and FEUP]

"""
Check and apply the ns-3 coding style to the files indicated in the PATH argument.
This script can be applied to all code files in a given path or to individual files.
"""

import argparse
import os
import shutil
import subprocess
import sys
from typing import Tuple


FILE_EXTENSIONS_TO_CHECK = [
    '.c',
    '.cc',
    '.h',
]

DIRECTORIES_TO_SKIP = [
    'bindings',
    'build',
    'cmake-cache',
    'doc',
    'testpy-output',
]


#########################################
# TODO: CHECK THESE VALUES
CLANG_FORMAT_MIN_VERSION = 14
CLANG_TIDY_MIN_VERSION = 14
#########################################


def check_coding_style(clang_format_path: str,
                       clang_tidy_path: str,
                       run_clang_tidy_path: str,
                       path: str,
                       fix: bool,
                       verbose: bool,
                       ) -> None:
    """
    Check the coding style in all text files in the given path.

    @param clang_format_path Clang-format path.
    @param clang_tidy_path Clang-tidy path.
    @param run_clang_tidy_path Run-clang-tidy path.
    @param path Path to the files.
    @param fix Whether to fix the files (True) or
               just check if they comply with the coding style (False).
    @param verbose Print additional information.
    """


    ############################################
    # TODO
    ############################################


def find_all_clang_tools_paths() -> Tuple[str, str, str]:
    """
    Find all clang tools paths.

    @return Tuple[clang_format_path, clang_tidy_path, run_clang_tidy_path]
    """

    # clang-format
    clang_format_path = find_clang_tool_path('clang-format') or \
                        find_clang_tool_path(f'clang-format-{CLANG_FORMAT_MIN_VERSION}')

    if get_clang_tool_major_version(clang_format_path) < CLANG_FORMAT_MIN_VERSION:
        raise RuntimeError(
            f'Error: Unable to find clang-format with version above {CLANG_FORMAT_MIN_VERSION}')

    # clang-tidy
    clang_tidy_path = find_clang_tool_path('clang-tidy') or \
                      find_clang_tool_path(f'clang-tidy-{CLANG_TIDY_MIN_VERSION}')

    if get_clang_tool_major_version(clang_tidy_path) < CLANG_TIDY_MIN_VERSION:
        raise RuntimeError(
            f'Error: Unable to find clang-tidy with version above {CLANG_TIDY_MIN_VERSION}')

    # run-clang-tidy
    # No need to check the version, since it is the same as clang-tidy
    (clang_tidy_basedir, clang_tidy_exe) = os.path.split(clang_tidy_path)
    run_clang_tidy_path = os.path.join(clang_tidy_basedir, f'run-{clang_tidy_exe}')

    return (clang_format_path, clang_tidy_path, run_clang_tidy_path)


def find_clang_tool_path(clang_tool: str, min_version: int) -> str:
    """
    Find the path of a clang tool (e.g., clang-format, clang-tidy).
    If the version of the tool is above the minimum version, return the path of the tool.
    If not, check if the exact version of the tool is installed and return its path.
    If the tool can not be found or its version is below the minimum version, raise an exception.

    @param clang_tool Name of the clang tool (e.g., clang-format).
    @param min_version Minimum version of the clang tool.
    @return Path to the clang tool binary, if it is found and its version is above the
            minimum version.
    """

    path = shutil.which(clang_tool)

    if not path:
        raise RuntimeError(f'Could not find any installation of {clang_tool}')

    version = get_clang_tool_major_version(path)

    if version < min_version:
        raise RuntimeError(
            f'Could not find {clang_tool} with a version above {min_version}')

    return path


def get_clang_tool_major_version(clang_tool_path: str) -> int:
    """
    Get the major version of a clang tool, given its path.
    For example, for a version '12.0.1', the major version is 12.

    @param clang_tool_path Path to the clang tool.
    @return Version of the clang tool.
    """

    process = subprocess.run(
        [clang_tool_path, '--version'],
        capture_output=True, text=True, check=True,
    )

    version = process.stdout.split('\n')[0].split(' ')[-1].split('-')[0]
    major_version = int(version.split('.')[0])

    return major_version


def skip_file(filename: str) -> bool:
    """
    Check if a file should be skipped.

    @param filename Name of the file.
    @return Whether the directory should be skipped or not.
    """

    _, extension = os.path.splitext(os.path.split(filename)[1])

    return extension not in FILE_EXTENSIONS_TO_CHECK


def skip_directory(dirpath: str) -> bool:
    """
    Check if a directory should be skipped.

    @param dirpath Directory path.
    @return Whether the directory should be skipped or not.
    """

    _, directory = os.path.split(dirpath)

    return (directory.startswith('.') and directory != '.') or \
            directory in DIRECTORIES_TO_SKIP


if __name__ == '__main__':

    parser = argparse.ArgumentParser(description=
        'Check and apply the ns-3 coding style to all code files in a given PATH.')

    parser.add_argument('path', action='store', type=str, help=
        'Path to the files.')

    parser.add_argument('--check', action='store_true', help=
        'Check if the files comply with the coding style. '
        'If they do not, this process will exit with a non-zero exit code '
        'and list them in the output.')

    parser.add_argument('-v', '--verbose', action='store_true', help=
        'Print additional information.')

    args = parser.parse_args()

    # Find the clang tools
    try:
        (clang_format_path, clang_tidy_path, run_clang_tidy_path) = find_all_clang_tools_paths()
    except Exception as e:
        print('Error finding clang tools paths:', e)
        sys.exit(1)

    # Main
    check_coding_style(
        clang_format_path,
        clang_tidy_path,
        run_clang_tidy_path,
        args.path,
        fix=(not args.check),
        verbose=args.verbose,
    )
