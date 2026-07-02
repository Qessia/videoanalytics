#include "broker.hpp"

#include <vector>

#include <zmq.hpp>

#include "config.hpp"
#include "message.hpp"

namespace va {

void run_broker() {
    const Config& cfg = config();

    zmq::context_t context(1);

    zmq::socket_t subscriber(context, zmq::socket_type::sub);
    for (const auto& s : cfg.sources) {
        subscriber.connect(s.port);
    }
    subscriber.set(zmq::sockopt::subscribe, "");

    std::vector<zmq::socket_t> workers;
    workers.reserve(cfg.workers.size());
    for (const auto& w : cfg.workers) {
        zmq::socket_t worker(context, zmq::socket_type::push);
        worker.connect(w);
        workers.push_back(std::move(worker));
    }

    while (true) {
        zmq::message_t address;
        zmq::message_t contents;
        if (!subscriber.recv(address, zmq::recv_flags::none)) {
            continue;
        }
        if (!subscriber.recv(contents, zmq::recv_flags::none)) {
            continue;
        }

        int idx = decode_address(to_string(address));
        if (idx < 0 || idx >= static_cast<int>(workers.size())) {
            continue;
        }

        workers[idx].send(address, zmq::send_flags::sndmore);
        workers[idx].send(contents, zmq::send_flags::none);
    }
}

}  // namespace va
