#include "order_book/order_book.hpp"
#include <iostream>

OrderBook::OrderBook() {}

void OrderBook::say_hello() const { std::cout << "Hello from order_book!" << std::endl; }
