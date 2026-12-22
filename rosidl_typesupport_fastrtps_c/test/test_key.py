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

from rosidl_typesupport_fastrtps_c import generate_typesupport_fastrtps_c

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

    generated = generate_typesupport_fastrtps_c(str(arguments_file))

    code = ''.join(Path(path).read_text() for path in generated)
    # the callback is set
    assert '_Keyed__cdr_deserialize_key\n};' in code

    start = code.index('impl_cdr_deserialize_key_key_test__msg__Keyed(')
    body = code[start:code.index('\n}\n', start)]
    # only the key members are read, in the order they are written by cdr_serialize_key
    assert 0 < body.index('// Field name: id') < body.index('// Field name: names')
    assert 'value' not in body
