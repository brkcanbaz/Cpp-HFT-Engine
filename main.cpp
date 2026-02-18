#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <map>
#include <memory>
#include <atomic> // Performans sayaci icin
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <string.h>

// --- PROTOKOL ---
struct __attribute__((packed)) NetworkOrder {
    int type;      // 0: BUY, 1: SELL
    double price;
    int amount;
};

enum class OrderType { BUY, SELL };

class Order {
public:
    int id;
    OrderType type;
    double price;
    int amount;
    Order(int _id, OrderType _type, double _price, int _amount) {
        id = _id; type = _type; price = _price; amount = _amount;
    }
};

class OrderBook {
private:
    std::mutex mtx;
    std::condition_variable cv;
    bool newWork = false;

    // Fiyat -> Emir Listesi (Unique Ptr ile otomatik bellek yonetimi)
    std::map<double, std::vector<std::unique_ptr<Order>>> asks;
    std::map<double, std::vector<std::unique_ptr<Order>>, std::greater<double>> bids;

public:
    // Istatistik icin atomic sayaclar (Lock gerektirmez)
    std::atomic<long> totalOrders{0};
    std::atomic<long> totalMatches{0};

    void addOrder(std::unique_ptr<Order> ord) {
        {
            std::lock_guard<std::mutex> guard(mtx);
            if (ord->type == OrderType::BUY) {
                bids[ord->price].push_back(std::move(ord));
            } else {
                asks[ord->price].push_back(std::move(ord));
            }
            newWork = true;
        }
        cv.notify_one();
        
        // Istatistik guncelle
        totalOrders++;
        if (totalOrders % 5000 == 0) {
            std::cout << "[STATS] Toplam Emir: " << totalOrders << " | Toplam Eslesme: " << totalMatches << std::endl;
        }
    }

    void runEngine() {
        while (true) {
            std::unique_lock<std::mutex> lock(mtx);
            cv.wait(lock, [this]{ return newWork; });

            while (true) {
                if (bids.empty() || asks.empty()) break;

                auto bestBid = bids.begin();
                auto bestAsk = asks.begin();

                // Fiyat eslesmiyor, donguden cik
                if (bestBid->first < bestAsk->first) break;

                auto& bidList = bestBid->second;
                auto& askList = bestAsk->second;

                if (bidList.empty()) { bids.erase(bestBid); continue; }
                if (askList.empty()) { asks.erase(bestAsk); continue; }

                Order* alici = bidList.front().get();
                Order* satici = askList.front().get();

                int miktar = std::min(alici->amount, satici->amount);
                alici->amount -= miktar;
                satici->amount -= miktar;
                
                // ESLESME GERCEKLESTI (Log yazmiyoruz, sayaci arttiriyoruz)
                totalMatches++;

                if (alici->amount == 0) {
                    bidList.erase(bidList.begin());
                    if (bidList.empty()) bids.erase(bestBid);
                }
                if (satici->amount == 0) {
                    askList.erase(askList.begin());
                    if (askList.empty()) asks.erase(bestAsk);
                }
            }
            newWork = false;
        }
    }
};

OrderBook globalBook;
int globalOrderID = 1;

void clientHandler(int client_socket) {
    NetworkOrder msg;
    while (true) {
        int valread = read(client_socket, &msg, sizeof(msg));
        
        if (valread <= 0) {
            close(client_socket);
            break;
        }

        if (valread == sizeof(NetworkOrder)) {
            OrderType type = (msg.type == 0) ? OrderType::BUY : OrderType::SELL;
            
            // Alignment Safe Copy
            double p = msg.price;
            int a = msg.amount;

            globalBook.addOrder(std::make_unique<Order>(globalOrderID++, type, p, a));
        }
    }
}

void serverThread() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(9090);
    
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    bind(server_fd, (struct sockaddr *)&address, sizeof(address));
    listen(server_fd, 10);

    std::cout << "======================================\n";
    std::cout << "🚀 HFT ENGINE v2.0 ONLINE (Port 9090)\n";
    std::cout << "======================================\n";

    while (true) {
        int addrlen = sizeof(address);
        int new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
        std::thread(clientHandler, new_socket).detach();
    }
}

int main() {
    std::thread t1(serverThread);
    globalBook.runEngine();
    t1.join();
    return 0;
}