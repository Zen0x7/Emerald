#pragma once

#include <boost/asio/awaitable.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/io_context.hpp>

#include <exception>
#include <utility>

namespace emerald::test {

template <class T>
T block_on(boost::asio::awaitable<T> work) {
  boost::asio::io_context io;
  T out{};
  std::exception_ptr error;
  boost::asio::co_spawn(
      io, std::move(work),
      [&](std::exception_ptr e, T value) {
        error = e;
        out = std::move(value);
      });
  io.run();
  if (error != nullptr) std::rethrow_exception(error);
  return out;
}

}  // namespace emerald::test
