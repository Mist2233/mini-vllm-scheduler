# MiniSched：模拟 LLM 推理引擎的连续批处理调度器（学习项目）

本项目使用 C++20 从零实现简化版 vLLM调度器，纯 CPU 模拟。支持连续批处理、Block 级显存管理（PagedAttention）、抢占以及 SJF 和 FCFS 两种不同调度策略。

## 项目初心
我是2023级计算机学生，说实话是个高分低能，但我不希望一直如此。我想了想，未来我想朝着 AI-Infra 方向发展，同时锻炼自己的 C++ 代码能力，所以希望能自己手敲一遍 vLLM 推理引擎的连续批处理调度器。如你所见，这是一个只有几百行代码的学习项目，甚至连玩具都说不上，但我相信它是我 AI-Infra 之路的第一步。

从写完这个项目开始，我打算用同样的方式学习更多的 AI-Infra 方向的知识。

## 核心概念
阅读本项目，需要你知道下面几个基本概念：

### Continuous Batching
即连续批处理。

这个概念是相对于“静态批处理”而提出的。

所谓静态批处理，就是一批 requests 同时开始，必须等所有 requests 都生成完才能开启下一批。提前完成的请求空占资源等待，GPU 利用率低。

而连续批处理，则是让所有的显存都能被利用起来，request 占用的 token 是连续的，优点是显存利用率高，缺点是设计复杂，需要更复杂的调度策略。

### KV Cache
每个 token 都对应一组 KV Cache。K 就是 Key，可以理解为标签，V 就是 Value，可以理解为标签下的内容。记录下来的 KV Cache，可以让后续 token 在生成时，对前面的 token 的参考有所权重，更准确地生成内容。

这些 KV Cache 的单位也是 token，也需要存储在显存中，并且是我们显存的主要占用量。

### Block & Block Table
这里可以对照着操作系统中页表的概念来看。简单理解，Block 就是操作系统中的 Page，而 Block Table 就是操作系统中的 Page Table。

Block其实就是固定大小的显存单元，而Block Table就是存储每个 Request 占用了哪些 Block（每个请求的逻辑块到物理块的映射）。

### Preemption
显存不足时把请求换出，腾空间给新请求。

## 项目架构
```
┌────────────────────────────────────────────┐
│                 Scheduler                  │
│   ┌─────────┐   ┌─────────┐   ┌─────────┐  │
│   │ waiting │──▶│ running │◀──│ swapped │  │
│   └─────────┘   └─────────┘   └─────────┘  │
│        │             │             │       │
│        └──────┬──────┘             │       │
│               ▼                    │       │
│        ┌──────────────┐            │       │
│        │ BlockManager │◀───────────┘       │
│        └──────────────┘                    │
└────────────────────────────────────────────┘
```

## 核心设计
- 三队列模型（waiting/running/swapped），与 vLLM 一致
- 策略可插拔：pick_next() 抽象出 FCFS / SJF
- 抢占两种触发场景：新请求准入时、请求增长时
- recompute 模式：被抢占请求保留 num_generated，重新分配 block

## 实验结果
| 指标 | FCFS | SJF | 差异 |
|------|------|-----|------|
| Avg latency | 254.55 | 235.35 | -7.5% |
| Max batch | 13 | 10 | 更紧凑 |
| Preemptions | 41 | 61 | SJF 更多 |

结论：SJF 平均延迟更低，但代价是抢占更多（长作业可能饿死）—— 体现延迟 vs 公平的 trade-off。

## 快速开始
```bash
cd mini_sched
cmake -S . -B build
cmake --build build
./build/mini_scheduler
```

## 学到了什么
- undefined reference：头文件找到了但 .cpp 没进 CMake
- 迭代器失效：边遍历边删除要用 it = erase(it)
- 重构回归：cnt++ 在重构时丢失，git diff 帮助定位
- auto 返回类型跨文件问题：用 using 别名固定类型
- 测试用例要有区分度：请求错开到达时策略无差别

## 与真实 vLLM 的差距
- 未实现：swap 模式抢占（只做了 recompute）
- 未实现：真正的并发执行（模拟是单线程的）
- 未实现：请求超时机制
- token 生成是均匀速率，未区分 prefill/decode 速度差异

## 未来改进
- 加 swap 模式抢占对比 recompute
- 加优先级调度策略
- 用真实模型（llama.cpp 集成）验证