# Adding a New Level to Vault Heist

All level configurations are stored in `levels/` as JSON files (`ActXLevelY.json`).

## 1. JSON Structure & Seeded Generator

Each level JSON file specifies a `levelId`, `levelName`, `optimalSteps`, `seed`, and a `generator` object:

```json
{
  "levelId": "2.1",
  "levelName": "Search Heist",
  "optimalSteps": 4,
  "seed": 42,
  "generator": {
    "type": "act2_bst",
    "count": 8,
    "minValue": 10,
    "maxValue": 90,
    "hasTarget": true
  }
}
```

## 2. Supported Generator Types (`LevelGenerator.cpp`)

- **`act1_tree`**: Generates general binary trees (`count`, `minValue`, `maxValue`, `traversalType` such as `PREORDER`, `INORDER`, `POSTORDER`, `LEVELORDER`).
- **`act2_bst`**: Generates BST permutations (`count`, `initialCount`, `insertCount`, `deleteCount`, `hasTarget`, `shape`: `"random"` or `"skewed"`).
- **`act3_avl`**: Generates AVL scenarios (`targetCase`: `"badges"`, `"single_rot"`, `"double_rot"`, `"insert_predict"`, `"kth"`).
- **`act4_heap`**: Generates MaxHeap arrays (`condition`: `"random"`, `"already_heap"`, `"reverse_sorted"`, `"duplicate_heavy"`).

## 3. Steps to Add a New Level

1. Copy an existing `levels/ActXLevelY.json` file and set a new `seed` and parameters.
2. Load it through `LevelBridge::loadLevel` or the matching `ActXLevelY` backend class.
3. Run `VaultHeist.exe --test` to verify tree/heap invariants with `Validator`.
