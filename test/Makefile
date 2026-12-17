all:client1 server client2 client3
client1:tcp_cli.cc
	g++ -o $@ $^ -std=c++11
client3:client3.cc
	g++ -o $@ $^ -std=c++11
client2:client2.cc
	g++ -o $@ $^ -std=c++11
server:tcp_svr.cc
	g++ -o $@ $^ -std=c++11
.PHONY:clean
clean:
	rm -rf client3