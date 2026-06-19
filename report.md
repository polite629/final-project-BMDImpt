# BMDImpt


## 組員與聯絡方式

| 姓名 | E-mail | 其他聯絡方式 |
|---|---|---|
| **陳宗禮** | **polite0629@gmail.com** | **0968795162** |

Demo 影片：**https://youtu.be/Ia7Abu4DDGw**

---

## 摘要

本專案在開源 RicBDD 套件上新增一套 edge-weighted `*BMD`（Binary Moment
Diagram）引擎，用於表示由 Boolean 輸入決定的整數值函數。實作採用 positive
Davio decomposition：

```text
f = f0 + x(f1 - f0) = base + x * diff
```

並將整數係數放在 edge weight 上。建立節點時，系統以最大公因數
（greatest common divisor, GCD）正規化兩條子邊，把共同因子提升到父 edge，
再透過 unique table 共享相同節點。運算層目前支援整數函數的加法、減法與乘法，
並使用 computed table 避免重複遞迴。

實驗以 2 至 12-bit unsigned adder 與 multiplier 比較 RicBDD 的 BDD 和本專案
`*BMD`。4-bit 全輸入列舉測試均通過。在 12-bit multiplier 中，BDD 使用
1,324,673 個 reachable internal nodes，而 `*BMD` 使用 46 個，顯示
edge-weighted Davio representation 對 word-level multiplication 的高度壓縮能力。

---

## 1. 研究動機與目標

BDD 使用 Shannon expansion 將 Boolean function 分解為兩個 cofactor：

```text
f = x * f1 + (1 - x) * f0
```

它適合處理 Boolean outputs，但 word-level arithmetic 通常需要將每一個 output
bit 分別表示。尤其 multiplier 會形成大量 carry 與 partial-product Boolean
relations，使 BDD 規模快速增加。

`*BMD` 改用線性的 positive Davio decomposition：

```text
f = f0 + x * (f1 - f0)
```

因此節點儲存「基準值」以及變數由 0 變成 1 時造成的「差值」。搭配 weighted
edges 後，二進位位權與算術運算中的共同係數可以直接記錄於 edge，不必展開成大量
不同 terminal 或 Boolean output nodes。

本專案目標如下：

1. 依照 RicBDD 的 node/manager、unique table、computed table 風格實作 `*BMD`。
2. 支援 canonical terminal、weighted edge、positive Davio node 與 GCD normalization。
3. 支援 `+`、`-`、`*` 三種 arithmetic apply operations。
4. 以 exhaustive test 驗證語意正確性。
5. 在 adder 與 multiplier 上比較 BDD／`*BMD` 的 node count、runtime 與估計記憶體。

---

## 2. 本專案的主要貢獻

以下為本學期在 RicBDD 上完成的專案貢獻：

1. **RicBDD 風格的 `*BMD` engine**  
   新增 `BmdNode`、`BmdNodeInt` 與 `BmdMgr`，可與原 BDD engine 並存。

2. **Edge-weighted function handle**  
   `BmdNode` 同時保存 node pointer 和 signed integer weight。所有常數共享唯一的
   terminal-one node，常數值由 incoming edge weight 決定。

3. **Positive Davio arithmetic apply**  
   直接根據 `base + x * diff` 的代數形式遞迴實作加、減、乘，不需先展開完整 truth
   table。

4. **GCD edge normalization 與 unique table**  
   將 base/diff edge weights 的共同因子提升到父 edge，提高 node sharing，並建立
   normalized unique-table key。

5. **Correctness 與 reproducible benchmark driver**  
   加入 4-bit exhaustive verification，以及 2、4、6、8、10、12-bit adder／
   multiplier 實驗。

6. **BDD multi-output reachable-node counting**  
   原 BDD 的 arithmetic output 是 bit-vector。本專案新增跨所有 output roots 的
   node union 計數，避免重複計算共享節點。

---

## 3. 既有成果與第三方內容揭露

### 3.1 不計入本專案貢獻的內容

- **RicBDD 原始套件**  
  來源：[ric2k1/RicBDD](https://github.com/ric2k1/RicBDD)。
  原專案提供 BDD node、BDD manager、ITE、complement edge、hash/cache template、
  Makefile 與部分測試程式。
- 原始檔案 `bddMgr.*`、`bddNode.*`、`myHash.h`、`myString.cpp` 的既有內容與演算法，
  均屬 RicBDD 原作者成果。
- BDD、Shannon expansion、Reed-Muller／positive Davio decomposition 與
  Binary Moment Diagram 理論均屬既有研究。
- `std::vector`、`std::map`、`std::set`、`std::chrono` 等皆為 C++ standard library。
- 專案沒有使用其他外部 decision-diagram library 或 benchmark framework。

### 3.2 授權

RicBDD repository 內含 GNU General Public License version 2。本專案保留原始授權檔
`LICENSE`，並在該程式基礎上新增與修改程式碼。

---

## 4. 系統設計

### 4.1 Weighted edge handle

`BmdNode` 是使用者操作的 function handle：

```cpp
size_t    _node;    // 指向 BmdNodeInt
long long _weight;  // incoming edge weight
```

若 handle 為 `(N, w)`，它代表：

```text
F = w * function(N)
```

系統只建立一個值為 1 的 terminal node，因此：

```text
constant(c) = c * terminal_one
```

例如 `0`、`5`、`-3` 分別是 weight 0、5、-3 指向同一 terminal。

### 4.2 Internal node

每個非 terminal 的 `BmdNodeInt` 保存：

```cpp
BmdNode  _base;
BmdNode  _diff;
unsigned _level;
```

其語意為：

```text
function(N) = base + x_level * diff
```

因此：

```text
x_level = 0  => function(N) = base
x_level = 1  => function(N) = base + diff
```

### 4.3 Variable ordering

實驗使用 interleaved ordering：

```text
a0, b0, a1, b1, ..., a(n-1), b(n-1)
```

RicBDD 以較大的 level 作為遞迴 top variable。BDD 與 `*BMD` 使用相同 support
ordering，以降低比較中由變數順序造成的不公平。

### 4.4 Unique table

normalized internal node 的 key 為：

```text
(level,
 base.node, base.weight,
 diff.node, diff.weight)
```

如果 key 已存在，`uniquify()` 回傳既有 node；否則建立新 node。這使等價的局部
decomposition 可以共享。

### 4.5 Computed table

apply cache key 包含：

```text
(operation,
 f.node, f.weight,
 g.node, g.weight)
```

因為 edge weight 是函數語意的一部分，所以不能只用 node pointer 當作 cache key。
對交換律成立的加法與乘法，輸入會先排序，讓 `(f,g)` 與 `(g,f)` 共用 cache entry。

---

## 5. 演算法

### 5.1 建立與正規化節點

```text
MAKE_NODE(level, base, diff):
    if diff == 0:
        return base

    factor = gcd(abs(base.weight), abs(diff.weight))
    if factor > 1:
        base.weight = base.weight / factor
        diff.weight = diff.weight / factor
    else:
        factor = 1

    if first_nonzero(base.weight, diff.weight) < 0:
        factor = -factor
        base.weight = -base.weight
        diff.weight = -diff.weight

    node = UNIQUE(level, base, diff)
    return EDGE(node, factor)
```

例如：

```text
base = 6A, diff = 9B
```

正規化後成為：

```text
3 * Node(base = 2A, diff = 3B)
```

`diff = 0` 時直接回傳 `base`，相當於刪除不依賴該變數的冗餘節點。

### 5.2 Apply 主流程

```text
APPLY(op, f, g):
    canonicalize operand order if op is commutative
    handle zero, one, identical operands, and terminal cases

    if computed table contains (op, f, g):
        return cached result

    v = highest level of f and g
    split f into f0 + x_v * fd
    split g into g0 + x_v * gd

    if op == ADD:
        r0 = APPLY(ADD, f0, g0)
        rd = APPLY(ADD, fd, gd)

    if op == SUB:
        r0 = APPLY(SUB, f0, g0)
        rd = APPLY(SUB, fd, gd)

    if op == MUL:
        r0 = APPLY(MUL, f0, g0)
        rd = f0*gd + fd*g0 + fd*gd

    result = MAKE_NODE(v, r0, rd)
    write result into computed table
    return result
```

乘法公式來自 Boolean variable 的 `x^2 = x`：

```text
(f0 + x*fd)(g0 + x*gd)
= f0g0 + x(f0gd + fdg0) + x^2(fdgd)
= f0g0 + x(f0gd + fdg0 + fdgd)
```

### 5.3 流程圖

```mermaid
flowchart TD
    A["APPLY(op, f, g)"] --> B{"Terminal / identity case?"}
    B -- Yes --> C["直接回傳結果"]
    B -- No --> D{"Computed table hit?"}
    D -- Yes --> E["回傳 cached result"]
    D -- No --> F["選擇最高 level v"]
    F --> G["分解 f = f0 + x_v fd<br/>g = g0 + x_v gd"]
    G --> H{"Operation"}
    H -- ADD --> I["r0=f0+g0<br/>rd=fd+gd"]
    H -- SUB --> J["r0=f0-g0<br/>rd=fd-gd"]
    H -- MUL --> K["r0=f0g0<br/>rd=f0gd+fdg0+fdgd"]
    I --> L["MAKE_NODE(v, r0, rd)"]
    J --> L
    K --> L
    L --> M["GCD normalization"]
    M --> N["Unique table lookup/create"]
    N --> O["更新 computed table 並回傳"]
```

---

## 6. 實作檔案

### 6.1 本專案新增

| 檔案 | 內容 |
|---|---|
| `bmdNode.h` | weighted handle、internal node interface |
| `bmdNode.cpp` | arithmetic operators、cofactor、evaluation、node counting |
| `bmdMgr.h` | manager、unique/cache key、operation enum |
| `bmdMgr.cpp` | initialization、normalization、uniquify、arithmetic apply |

### 6.2 本專案修改

| 檔案 | 修改內容 |
|---|---|
| `bddNode.h` | 新增 single-root／multi-root reachable node count API |
| `bddNode.cpp` | 實作共享節點不重複計數的 DFS |
| `testBdd.cpp` | 改為 correctness test 與 BDD／`*BMD` benchmark driver |
| `README.md` | 指向本報告，補上快速執行方式 |

### 6.3 保留但未作為主要成果

`bddMgr.*`、`myHash.h`、`myString.cpp`、`Makefile` 和 `LICENSE` 主要沿用 RicBDD。

---

## 7. 編譯、執行與測試

### 7.1 環境需求

- Linux 或相容的 POSIX 環境
- GNU Make
- 支援 C++11 lambda 與 `<chrono>` 的 `g++`

### 7.2 編譯

```bash
cd /home/chen/final_project/RicBDD
make clean
make
```

成功後會產生：

```text
testBdd
```

### 7.3 執行全部測試與實驗

```bash
./testBdd
```

程式先執行 self-test。只有全部通過後才輸出 benchmark：

```text
Self-test add: PASS
Self-test mul: PASS
Self-test sub: PASS
```

### 7.4 Correctness test

Self-test 使用 4-bit exhaustive enumeration，列舉全部：

```text
A in [0, 15]
B in [0, 15]
```

共 256 組 `(A,B)`，分別驗證：

- BDD adder 與 `A+B`
- BDD multiplier 與 `A*B`
- `*BMD` adder 與 `A+B`
- `*BMD` multiplier 與 `A*B`
- `*BMD` subtractor 與 signed integer `A-B`

---

## 8. 實驗設計

### 8.1 Benchmarks

測試兩類 unsigned arithmetic functions：

- n-bit ripple-carry adder
- n-bit shift-and-add multiplier

輸入寬度：

```text
n = 2, 4, 6, 8, 10, 12
```

### 8.2 BDD 建構方式

BDD 將每個 input/output 視為 Boolean bit：

- adder 由 XOR、AND、OR 建立 sum 與 carry；
- multiplier 建立 partial products，再以 bit-vector adders 累加；
- output 是多個 BDD roots。

`bddNodes` 是所有 output roots 可到達之 internal nodes 的聯集大小，因此共享 node
只計算一次。

### 8.3 *BMD 建構方式

先將 input bits 組成整數函數：

```text
A = a0 + 2a1 + 4a2 + ... + 2^(n-1)a(n-1)
B = b0 + 2b1 + 4b2 + ... + 2^(n-1)b(n-1)
```

再直接建立：

```text
A + B
A * B
```

這反映 BDD 的 bit-level construction 與 `*BMD` 的 word-level arithmetic
construction 差異。

### 8.4 評估指標

| 欄位 | 定義 |
|---|---|
| `bddNodes` | BDD output roots 的 reachable internal node union |
| `bmdNodes` | `*BMD` root 的 reachable internal nodes |
| `bddMs` | 建立 BDD arithmetic outputs 的 wall-clock time |
| `bmdMs` | 建立最終 `*BMD` arithmetic operation 的 wall-clock time |
| `bddMem` | `bddNodes * sizeof(BddNodeInt)` |
| `bmdMem` | `bmdNodes * sizeof(BmdNodeInt)` |

記憶體欄位是 **node payload estimate**，不包含 hash buckets、computed table、
allocator metadata、manager 和暫時物件，因此不等同 process peak RSS。

`bmdMs` 常低於 0.1 ms，單次量測容易受 timer resolution、CPU scheduling 與 cache
狀態影響；應將其視為量級參考，而不是精密的 microbenchmark。

---

## 9. 實驗結果

執行日期：2026-06-19  
指令：`make clean && make && ./testBdd`

```text
Self-test add: PASS
Self-test mul: PASS
Self-test sub: PASS

op         width    bddNodes    bmdNodes       bddMs       bmdMs      bddMem      bmdMem
add            2           8           4       0.006       0.001         192         224
mul            2          11           6       0.007       0.002         264         336
add            4          18           8       0.009       0.001         432         448
mul            4         152          14       0.114       0.004        3648         784
add            6          28          12       0.012       0.002         672         672
mul            6        1510          22       1.249       0.011       36240        1232
add            8          38          16       0.017       0.005         912         896
mul            8       14557          30      16.672       0.017      349368        1680
add           10          48          20       0.026       0.005        1152        1120
mul           10      139403          38     371.550       0.030     3345672        2128
add           12          58          24       0.032       0.016        1392        1344
mul           12     1324673          46    7068.625       0.042    31792152        2576
```

不同機器與不同執行次數的 runtime 會變動；node count 在相同程式與 ordering 下應保持
一致。

---

## 10. 結果分析

### 10.1 Adder

interleaved ordering 對 ripple-carry adder 友善，因此 BDD 與 `*BMD` node count
皆近似線性成長。12-bit adder 的 BDD 為 58 nodes，`*BMD` 為 24 nodes。這說明
`*BMD` 在加法上較精簡，但 BDD 並未發生嚴重爆炸。

小規模測試中，`BmdNodeInt` 因需要保存兩個 weighted handles，單一 node 比
`BddNodeInt` 大。因此 2-bit 與 4-bit adder 的估計記憶體不一定優於 BDD；直到
共享節點數的優勢足以抵銷 node payload 大小後，`*BMD` 才顯示記憶體優勢。

### 10.2 Multiplier

multiplier 的差異非常明顯：

| Width | BDD nodes | *BMD nodes | Node ratio (BDD / *BMD) |
|---:|---:|---:|---:|
| 4 | 152 | 14 | 10.9x |
| 6 | 1,510 | 22 | 68.6x |
| 8 | 14,557 | 30 | 485.2x |
| 10 | 139,403 | 38 | 3,668.5x |
| 12 | 1,324,673 | 46 | 28,797.2x |

BDD 必須表示每個 output bit 的 Boolean relation；位寬增加時，partial products 和
carry dependencies 使 reachable graph 快速增長。

`*BMD` 則直接表示整數多項式 `A*B`。二進位位權與乘法產生的係數可以放在 weighted
edges，GCD normalization 又能將共同因子提升並共享 normalized internal nodes。
因此 12-bit multiplier 只需 46 個 reachable internal nodes。

### 10.3 公平性與解讀限制

- 兩個 engine 使用相同 input variable ordering，但前端建構層級不同：BDD 使用
  bit-level gates，`*BMD` 使用 word-level arithmetic operations。這正是本實驗要
  評估的 representation 差異，但不是 gate-by-gate construction cost 的比較。
- BDD 計時包含建立全部 output bit functions；`*BMD` 計時只包含最終 `A+B` 或
  `A*B`，word construction 在計時區段之前完成。因此 runtime 結果主要展示核心
  operation cost，不能視為完整 parser-to-result end-to-end benchmark。
- 本實驗沒有輸入標準 Verilog／BLIF benchmark。
- 整數 edge weight 使用 `long long`，超出範圍時可能 overflow；目前測試位寬不會觸發。

---

## 11. 實作上值得注意之處

1. **Weight 必須納入 equality、hash 與 cache key**  
   相同 node pointer 搭配不同 weight 代表不同函數。

2. **Canonical terminal**  
   所有整數常數共享 terminal-one，避免建立大量 integer terminals。

3. **Sign normalization**  
   `makeNode()` 將第一個非零 normalized edge weight 固定為正，降低等價節點因整體
   負號位置不同而無法共享的情況。

4. **Reference-count lifecycle**  
   manager reset 時先清除 supports 與 cache，再依 level 由高到低釋放 internal
   nodes，最後釋放 terminal。

5. **Reachable nodes 而非 unique-table size**  
   實驗只計算輸出實際可到達的 nodes，避免將建構過程中的暫時節點誤算為結果大小。

---


## 12. 結論與未來工作

本專案完成一個可在 RicBDD 架構中運作的 edge-weighted `*BMD` prototype，包含
positive Davio node、single terminal、GCD normalization、unique table、computed
table、加減乘運算、evaluation 與 reachable node counting。

實驗顯示，adder 在良好 ordering 下兩種 representation 都能維持線性規模；
multiplier 則顯示明顯差距。12-bit 時 `*BMD` 的 node count 比 BDD 少約
28,797 倍，支持 `*BMD` 特別適合 word-level arithmetic 的預期。

未來工作包括：

- 支援 Verilog、BLIF 或其他 circuit format；
- 增加 更多 benchmark

---

## 參考文獻

1. R. E. Bryant and Y.-A. Chen, “Verification of Arithmetic Circuits with
   Binary Moment Diagrams,” *Proceedings of the 32nd ACM/IEEE Design Automation
   Conference (DAC)*, 1995.
2. R. E. Bryant, “Graph-Based Algorithms for Boolean Function Manipulation,”
   *IEEE Transactions on Computers*, vol. C-35, no. 8, pp. 677–691, 1986.
3. R. E. Bryant, “Symbolic Boolean Manipulation with Ordered Binary-Decision
   Diagrams,” *ACM Computing Surveys*, vol. 24, no. 3, pp. 293–318, 1992.
4. Chung-Yang (Ric) Huang, “RicBDD: A simple yet decent Binary Decision Diagram
   package,” GitHub repository: <https://github.com/ric2k1/RicBDD>.
5. 課程投影片，Advanced BDD Techniques：Reed-Muller expansion、positive Davio
   form 與 `*BMD` weighted-edge normalization。
