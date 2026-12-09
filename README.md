# TINY 编译器
> 四川大学（SCU） 2025编译原理课程设计

本项目以 Kenneth C. Louden《编译原理：原理与实践》中的 **TINY 编译器**为起点，在保留完整"词法 → 语法 → 语义 → 目标代码生成"流水线骨架的基础上，针对原始 TINY 过于简陋的限制做了多项扩展与优化。原始 TINY 不支持 `else` 分支、没有声明语句、比较运算符只有 `<` 和 `=`、没有语法树可视化——本设计围绕这几个最明显的痛点展开改造。

## 一、改造清单

### 1. 词法分析（`GLOBALS.H` + `SCAN.C`）

**原始 TINY**：保留字 8 个（if / then / else / end / repeat / until / read / write）；比较运算符只有 `<` 和 `=`；没有声明相关的关键字。

**本次修改**：
- 新增保留字 `int`、`int[]`，识别为 `INT`、`ARR` token。
- 新增多字符比较运算符：`>`（`GT`）、`<=`（`LE`）、`>=`（`GE`），`=` 保持为 `EQ`。
- 新增单字符自增运算符 `++`（`PP` token）。
- 常量识别器扩展：除整数外，词法层可识别带小数点和科学计数法的数值形式，统一映射到 `NUM`（`FLOAT` 枚举项已预留，可作为后继实验点）。
- 为支持多变量声明 `int a,b,c;` 和数组声明 `int[] arr;`，标识符在词法层允许包含 `,`、`[`、`]`。

对应改动位置：
- `GLOBALS.H` 中 `TokenType` 枚举扩展：`INT`、`FLOAT`、`ARR`、`GT`、`LE`、`GE`、`PP`。
- `SCAN.C` 中 `reservedWords` 表增加两项，`START` 状态中补全 `>`/`>=`、`++` 的分支，`INNUM` 状态中增加 `.`、`e/E` 的容错路径，`INID` 分支的允许字符集加入 `,`、`[`、`]`。

### 2. 语法分析（`PARSE.C`）

**原始 TINY**：`if-then-end` 不含 else；语句只有 4 种（赋值、read、write、条件、循环）；表达式只有 `<`、`=` 两种比较。

**本次修改**：
- 为 `if_stmt` 增加可选 `else` 分支，占用 `IfK` 节点的 `child[2]`。同步在 `stmt_sequence` 的停止条件中加入 `ELSE`，避免嵌套时 `else` 被吞掉。
- 新增声明语句解析：
  - `define_stmt` 处理 `int` 声明，支持 `int a,b,c`（多变量写成链式 `IntK` 节点）和 `int x := expr`（带初始化）；
  - `arr_stmt` 处理 `int[]` 数组声明，目前只建立语法节点，没有下游代码生成（见限制说明）。
- 比较运算扩展为 `<`、`>`、`<=`、`>=`、`=` 五种。
- 新增 `++` 运算符的语法处理：
  - 表达式末尾的 `a++` 在 `simple_exp` 层构造 `OpK(PP)` 节点；
  - `(a)++` 的位置检查通过一个文件级 `depth` 变量近似实现（在括号内重置为 0），用来限制 `++` 必须直接作用于标识符或括号表达式。

### 3. 全局数据结构（`GLOBALS.H` + `UTIL.C`）

- `StmtKind` 枚举新增 `IntK`、`ArrK` 两种语句类型。
- 语法树节点 `child[MAXCHILDREN]` 仍保留 `MAXCHILDREN = 3`，刚好容纳新增的 `if-else` 的 else 子句和声明初始化表达式。
- `UTIL.C` 的 `printTree` 和 `printToken` 补充了 `IntK`、`ArrK`、`INT`、`ARR`、`PP` 的打印逻辑。

### 4. 语义分析（`ANALYZE.C`）

**原始 TINY**：类型检查覆盖 if 条件、repeat 条件、赋值、write 表达式。

**本次修改**：
- 在 `checkNode` 中新增对 `++` 运算符的类型合法性检查：`++` 必须只有左操作数、左操作数必须是 `IdK` 节点、操作数类型必须是 `Integer`。
- 比较运算符类型检查复用原框架——所有比较运算子节点要求 `Integer`，结果类型标记为 `Boolean`。
- 符号表框架不变（链式哈希表），但 `IntK`/`ArrK` 声明节点暂不主动插入符号表，变量仍在首次赋值或读取时由原有逻辑 `st_insert` 分配内存位置。

### 5. 目标代码生成（`CGEN.C`）

**原始 TINY**：只生成 `<` 和 `=` 两种比较运算的 TM 条件跳转代码。

**本次修改**：
- 为 `>`、`>=`、`<=` 三种比较运算符补充 TM 代码生成，分别使用 TM 指令集的 `JGT`、`JGE`、`JLE`（沿用 `EQ` 和 `LT` 的"subtract + jump + 真假分支"模板）。
- `PP` 运算符的代码生成暂未实现，已登记为已知限制。

### 6. 语法树可视化（`MAKEDOT.C` + `MAKEDOT.H`，新增文件）

原始 TINY 只会在屏幕上以缩进形式打印语法树。本次新增完整的 Graphviz 可视化：
- `CreateGraphvizFormat` 递归遍历语法树，为每个节点生成 `digraph` 的 DOT 节点和边声明，边带 `L`/`R` 标签区分左右子树。
- `outputGraphvizFormat` 负责生成文件并在 Windows 下调用 `dot -Tjpg` 渲染成图片。该函数在 `MAIN.C` 中 `TraceParse == TRUE` 时自动执行。

## 二、构建与使用

环境要求：Windows + MinGW-w64。

```bat
g++ -std=c++11 SCAN.C ANALYZE.C MAIN.C CGEN.C SYMTAB.C CODE.C PARSE.C MAKEDOT.C UTIL.C -o tiny.exe
```

运行：
```bat
tiny.exe <源程序文件名>          :: 默认追加 .tny 扩展名
tm.exe  <目标程序文件名>          :: 交互式 TM 模拟器
```

编译器会在源程序所在目录生成：
- `<程序名>.tm`：TM 汇编代码；
- `<源文件>.dot`：语法树 DOT 描述；
- `<源文件>.jpg`：语法树图片（需系统已安装 Graphviz 并将 `dot` 加入 PATH，否则仅生成 `.dot`）。

## 三、语法概览

```text
program        → stmt-sequence
stmt-sequence  → statement { ; statement }
statement      → if-stmt | repeat-stmt | assign-stmt
               | read-stmt | write-stmt | declare-stmt ★ | array-decl ★
if-stmt        → if exp then stmt-sequence [ else stmt-sequence ] ★ end
repeat-stmt    → repeat stmt-sequence until exp
assign-stmt    → identifier := factor
read-stmt      → read identifier
write-stmt     → write exp
declare-stmt ★ → int identifier { , identifier } [ := factor ]
array-decl   ★ → int[] identifier
exp            → simple-exp [ ( < | > ★ | <= ★ | >= ★ | = ) simple-exp ]
simple-exp     → term [ ++ ★ ] { ( + | - ) term }
term           → factor { ( * | / ) factor }
factor         → number | identifier | ( exp ) [ ++ ★ ]
```

## 参考

Kenneth C. Louden. *Compiler Construction: Principles and Practice*. Thomson Learning, 1997.
