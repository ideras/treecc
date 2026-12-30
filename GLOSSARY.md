# treecc

treecc turns a description of tree nodes and the operations on them into source code for a chosen output language.

## Memory

**Ownership mode**:
The policy, chosen once per input file, that decides who keeps a node alive: `unique`, `shared` or `arena`.
_Avoid_: Allocator option, pointer type

**Arena**:
The **ownership mode** in which one region owns every node and releases them all together.
_Avoid_: Pool, block allocator

**State type**:
The type that carries tree-building context, named `YYNODESTATE` unless renamed.
_Avoid_: YYSTATE

**Owned child**:
A node that belongs to the field that holds it. In `unique` and `shared` mode the field keeps it alive; in `arena` mode the **arena** does.
_Avoid_: Child pointer, strong reference

**Borrowed node**:
A node that is referred to without being kept alive, such as the target of a symbol reference or the argument of an **operation**.
_Avoid_: Weak pointer, raw node

## Operations

**Operation**:
A function over nodes whose behaviour is given separately for each node type.
_Avoid_: Visitor, method

**Operation case**:
The code an **operation** runs for particular node types or enumerated values.
_Avoid_: Handler, overload

**Trigger**:
An **operation** parameter whose node type or enumerated value selects the **operation case**.
_Avoid_: Dispatch argument
