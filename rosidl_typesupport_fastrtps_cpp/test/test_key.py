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

from rosidl_typesupport_fastrtps_cpp import generate_cpp

RESOURCE_DIR = Path(__file__).parents[1] / 'resource'

IDL = """\
module key_test {
  module msg {
    struct Keyed {
      @key long id;
      @key string names[2];
      double value;
    };
  };
};
"""


def test_deserialize_key(tmp_path):
    (tmp_path / 'msg').mkdir()
    (tmp_path / 'msg' / 'Keyed.idl').write_text(IDL)
    arguments_file = tmp_path / 'arguments.json'
    arguments_file.write_text(json.dumps({
        'package_name': 'key_test',
        'idl_tuples': [f'{tmp_path}:msg/Keyed.idl'],
        'output_dir': str(tmp_path / 'out'),
        'template_dir': str(RESOURCE_DIR),
        'target_dependencies': [],
    }))

    generated = generate_cpp(str(arguments_file))

    code = ''.join(Path(path).read_text() for path in generated)
    # the callback is set
    assert '_Keyed__cdr_deserialize_key\n};' in code

    # the declaration ends with a semicolon, skip to the definition
    match = re.search(r'\ncdr_deserialize_key\([^;{]*\)\n{\n.*?// Member.*?\n}\n', code, re.DOTALL)
    assert match is not None
    body = match[0]
    # only the key members are read, in the order they are written by cdr_serialize_key
    assert 0 < body.index('// Member: id') < body.index('// Member: names')
    assert 'value' not in body
