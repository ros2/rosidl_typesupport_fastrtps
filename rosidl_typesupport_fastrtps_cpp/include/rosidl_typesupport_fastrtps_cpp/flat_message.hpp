// Copyright 2026 Open Source Robotics Foundation, Inc.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifndef ROSIDL_TYPESUPPORT_FASTRTPS_CPP__FLAT_MESSAGE_HPP_
#define ROSIDL_TYPESUPPORT_FASTRTPS_CPP__FLAT_MESSAGE_HPP_

#include <fastcdr/Cdr.h>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <type_traits>

namespace rosidl_typesupport_fastrtps_cpp
{

/// Tells whether a message is equivalent to an array of primitives of the same size.
/**
 * In memory and in CDR such a message is a sequence of primitives without any gaps, regardless of
 * the position in the stream. Therefore an array of these messages can be passed to Fast CDR as
 * one array of primitives, which is copied at once unless the byte order differs.
 *
 * The generated code specializes this for all messages that qualify by the type of their members.
 * element_size is the size of the primitives, or 0 if the message is not flat.
 */
template<typename MessageT>
struct FlatMessage
{
  static constexpr size_t element_size = 0;
};

struct FlatMember
{
  /// Size of the primitives this member consists of, 0 if it is not flat
  size_t element_size;
  /// Size of the whole member
  size_t size;
};

/// Compute FlatMessage::element_size from all the members of a message
template<typename MessageT>
constexpr size_t get_flat_element_size(std::initializer_list<FlatMember> members)
{
  if (!std::is_trivially_copyable<MessageT>::value || !std::is_standard_layout<MessageT>::value) {
    return 0;
  }
  size_t element_size = 0;
  size_t total_size = 0;
  for (const FlatMember & member : members) {
    if (member.element_size == 0 ||
      (element_size != 0 && element_size != member.element_size))
    {
      return 0;
    }
    element_size = member.element_size;
    total_size += member.size;
  }
  // there must not be any padding
  return total_size == sizeof(MessageT) ? element_size : 0;
}

namespace detail
{
template<size_t ElementSize>
struct FlatElement
{
  // not flat, the functions below must not be called, but have to compile
  using type = uint8_t;
};
template<>
struct FlatElement<2> {using type = uint16_t;};
template<>
struct FlatElement<4> {using type = uint32_t;};
template<>
struct FlatElement<8> {using type = uint64_t;};
}  // namespace detail

/// Serialize consecutive flat messages, equivalent to serializing one after another.
template<typename MessageT>
void cdr_serialize_flat_messages(
  eprosima::fastcdr::Cdr & cdr, const MessageT * messages, size_t count)
{
  using Element = typename detail::FlatElement<FlatMessage<MessageT>::element_size>::type;
  if (count > 0) {
    cdr.serialize_array(
      reinterpret_cast<const Element *>(messages), count * (sizeof(MessageT) / sizeof(Element)));
  }
}

/// Deserialize consecutive flat messages, equivalent to deserializing one after another.
template<typename MessageT>
void cdr_deserialize_flat_messages(
  eprosima::fastcdr::Cdr & cdr, MessageT * messages, size_t count)
{
  using Element = typename detail::FlatElement<FlatMessage<MessageT>::element_size>::type;
  if (count > 0) {
    cdr.deserialize_array(
      reinterpret_cast<Element *>(messages), count * (sizeof(MessageT) / sizeof(Element)));
  }
}

/// Size of consecutive flat messages, including the alignment of the first one.
template<typename MessageT>
size_t get_serialized_size_flat_messages(size_t count, size_t current_alignment)
{
  using Element = typename detail::FlatElement<FlatMessage<MessageT>::element_size>::type;
  if (count == 0) {
    return 0;
  }
  return eprosima::fastcdr::Cdr::alignment(current_alignment, sizeof(Element)) +
         count * sizeof(MessageT);
}

}  // namespace rosidl_typesupport_fastrtps_cpp

#endif  // ROSIDL_TYPESUPPORT_FASTRTPS_CPP__FLAT_MESSAGE_HPP_
