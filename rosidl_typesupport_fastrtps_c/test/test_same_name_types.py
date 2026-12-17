# Copyright 2026 Open Source Robotics Foundation, Inc.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

import json
from pathlib import Path
import re

from rosidl_typesupport_fastrtps_c import generate_typesupport_fastrtps_c

RESOURCE_DIR = Path(__file__).parents[1] / 'resource'

IDL = """\
module %s {
  module msg {
    struct Time {
      uint32 sec;
    };
  };
};
"""


def generate_aliases(tmp_path, package_name):
    """Generate a 'Time' message and return the type aliases declared per file."""
    package_dir = tmp_path / package_name
    (package_dir / 'msg').mkdir(parents=True)
    (package_dir / 'msg' / 'Time.idl').write_text(IDL % package_name)
    arguments_file = package_dir / 'arguments.json'
    arguments_file.write_text(json.dumps({
        'package_name': package_name,
        'idl_tuples': [f'{package_dir}:msg/Time.idl'],
        'output_dir': str(package_dir / 'out'),
        'template_dir': str(RESOURCE_DIR),
        'target_dependencies': [],
    }))

    generated = generate_typesupport_fastrtps_c(str(arguments_file))

    # Only aliases at global scope, i.e. without indentation, can collide.
    return {
        Path(path).name: set(re.findall(r'^using (\w+) =', Path(path).read_text(), re.MULTILINE))
        for path in generated
    }


def test_same_name_types_do_not_share_aliases(tmp_path):
    # The generated impl headers of nested messages are included into the same
    # translation unit, so types with the same name from different packages
    # must not declare the same global alias.
    aliases_a = generate_aliases(tmp_path, 'package_a')
    aliases_b = generate_aliases(tmp_path, 'package_b')

    all_a = set().union(*aliases_a.values())
    all_b = set().union(*aliases_b.values())
    assert '_package_a__msg__Time__ros_msg_type' in all_a
    assert '_package_b__msg__Time__ros_msg_type' in all_b
    assert all_a.isdisjoint(all_b)
