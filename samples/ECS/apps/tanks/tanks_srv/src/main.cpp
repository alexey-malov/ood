#include <boost/asio.hpp>
#include <iostream>

int main()
{
	boost::asio::io_context io;
	std::cout << "tanks_srv starting\n";
	io.run();
	return 0;
}
