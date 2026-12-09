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

from rosidl_typesupport_fastrtps_cpp import generate_cpp

RESOURCE_DIR = Path(__file__).parents[1] / 'resource'

IDL = """\
module wchar_test {
  module msg {
    struct Wide {
      @key wchar keyed[2];
      wchar fixed[3];
      sequence<wchar> unbounded;
      sequence<wchar, 4> bounded;
    };
  };
};
"""


def test_wchar_arrays_and_sequences(tmp_path):
    (tmp_path / 'msg').mkdir()
    (tmp_path / 'msg' / 'Wide.idl').write_text(IDL)
    arguments_file = tmp_path / 'arguments.json'
    arguments_file.write_text(json.dumps({
        'package_name': 'wchar_test',
        'idl_tuples': [f'{tmp_path}:msg/Wide.idl'],
        'output_dir': str(tmp_path / 'out'),
        'template_dir': str(RESOURCE_DIR),
        'target_dependencies': [],
    }))

    generated = generate_cpp(str(arguments_file))

    code = ''.join(Path(path).read_text() for path in generated)
    # Fast CDR has no serialization for containers of char16_t
    for member in ('keyed', 'fixed', 'unbounded', 'bounded'):
        assert f'cdr << ros_message.{member};' not in code
        assert f'cdr >> ros_message.{member};' not in code
