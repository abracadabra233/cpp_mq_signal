# Signal Demo

MQ Signal 库使用示例

## 核心用法

### 1. 创建 Signal 和 EventLoop

```cpp
#include "mq_signal/mq_signal.h"

MqttConfig config;
config.broker_host = "localhost";
config.broker_port = 1883;

auto [signal, event_loop] = Signal::create("peer1", SignalRole::Caller, config);
```

### 2. 启动事件处理线程

```cpp
void eventHandlerThread(std::shared_ptr<Signal> signal,
                        std::shared_ptr<SignalEventLoop> event_loop) {
  bool should_exit = false;
  while (!should_exit) {
    auto event = event_loop->poll();
    if (event.has_value()) {
      // 处理事件
      switch (event->type) {
        case SignalEvent::Type::Connected:
          // MQTT 连接成功
          break;
        case SignalEvent::Type::Disconnected:
          // MQTT 连接断开，退出循环，也可以不急着退出，mqtt会自动重连，连上会再度触发 Connected 事件
          should_exit = true;
          break;
        case SignalEvent::Type::RemoteOnline: {
          auto remote_id = std::get<std::string>(event->data);
          // 远程 peer 上线
          break;
        }
        case SignalEvent::Type::RemoteOffline: {
          auto remote_id = std::get<std::string>(event->data);
          // 远程 peer 下线
          break;
        }
        case SignalEvent::Type::SignalMessage: {
          auto payload = std::get<SignalPayload>(event->data);
          // 收到信号消息
          break;
        }
      }
    }
  }
}

// 启动线程
std::thread event_thread(eventHandlerThread, signal, event_loop);
```

### 3. 使用 Signal

```cpp
// 订阅远程 peer 状态
signal->subscribeRemoteStatus("peer2", SignalRole::Callee);

// 发送信号消息
SignalPayload payload;
payload.from_id = "peer1";
payload.payload = "message content";
payload.signal_type = SignalType::Offer;
signal->publishSignalMessage("peer2", payload, SignalRole::Callee);
```

### 4. 清理

```cpp
// Signal 销毁时会自动推送 Disconnected 事件
// 事件线程收到后会自动退出
signal.reset();
event_thread.join();
```

## 运行示例

```bash
# 编译
cmake --preset x86_64 && cmake --build --preset release-x86_64

exec_dir=build/x86_64/3rdparty/mq_signal/examples/Release

# Caller 端
${exec_dir}/signal_demo peer1 Caller localhost 1883 peer2

# Callee 端
${exec_dir}/signal_demo peer2 Callee localhost 1883 peer1
```
