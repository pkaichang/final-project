# Final Project Report: Store Inventory and Multi-Batch Pricing System

## 0. Basic Information

| Item | Content |
| --- | --- |
| Name | 彭凱晟 |
| Student ID | 115550044 |
| GitHub repo URL | https://github.com/pkaichang/final-project |
| Development environment | Windows、Visual Studio Code、MSYS2 GCC 16.1.0；使用 mingw32-make 建置 |
| Did you use AI? | Yes |

## 1. Program Structure

| File | Job | Main functions / contents |
| --- | --- | --- |
| `main.c` | 讀取指令、解析參數、保存系統狀態，並呼叫其他檔案的函式。負責 SAVE／LOAD 的開關檔及 QUIT 清理。 | `main()`；商品起點 `head`、購物車起點 `c_head`、批次計數 `batches`、`promo`、`totals` |
| `store.c` | 實作商品與批次串列、購物車、結帳、促銷、贈品、報表、存讀檔及記憶體釋放。 | `import()`、`add()`、`checkout()`、`take_stock()`、`pick_gift()`、`query()`、`report()`、`save()`、`load()`、`free_all()`、`free_all_carts()` 等 |
| `store.h` | 讓不同 `.c` 檔案共用資料型別與函式介面。 | `Batch`、`Product`、`CartItem`、`Cart`、`Totals`、`Promo` 定義及函式宣告 |
| `struct.c` | 目前僅包含 `#include "store.h"`，沒有實作函式，也未列入 Makefile 的編譯來源。 | 無；結構定義集中於 `store.h` |
| `checker.c` | 助教提供的獨立測試工具，比對標準輸出與存檔。它有自己的 `main()`，不屬於 inventory 的編譯來源。 | 獨立建置並執行 checker |

Makefile 的 `SRCS` 為 `main.c store.c`，`HDRS` 為 `store.h`。程式以 C 與標準函式庫實作，沒有在 `.c` 檔中 include 另一個 `.c` 檔。

`main()` 使用 `fgets()` 從標準輸入讀取一整行，再用 `strcspn()` 移除行尾 CR／LF。需要參數的指令使用 `strtok()` 分割，數值以 `atoi()` 轉換。命令由標準輸入讀取；`IMPORT`、`SAVE`、`LOAD` 則依命令中的檔名讀寫文字檔案。

## 2. Data Structures

以下為 `store.h` 中使用的結構欄位：

```c
typedef struct Batch {
    int qty;
    int unit_cost;
    int batch_id;
    struct Batch *next;
} Batch;

typedef struct Product {
    char pid[16];
    char name[35];
    int price;
    Batch *first_batch;
    struct Product *next;
} Product;

typedef struct CartItem {
    char pid[16];
    int qty;
    struct CartItem *next;
} CartItem;

typedef struct Cart {
    char cid[16];
    CartItem *first_item;
    struct Cart *next;
} Cart;

typedef struct Totals {
    int revenue;
    int cogs;
    int gift_cost;
} Totals;

typedef struct Promo {
    char A[16];
    int N;
    char B[16];
    int P;
    int active;
} Promo;
```

商品與批次的連結方式如下。批次編號由全系統共用，因此同一商品的批次編號不一定連續。

```text
head
 |
 v
Product P001 ----next----> Product P002 ----next----> NULL
 | first_batch             | first_batch
 v                         v
Batch #1                   Batch #2
 | next                    | next
 v                         v
Batch #3                   NULL
 | next
 v
NULL
```

購物車也使用串列，每台車各自保存品項串列：

```text
c_head
 |
 v
Cart C1 --------next-----> Cart C2 --------next-----> NULL
 | first_item              | first_item
 v                         v
Item P001                  NULL
 | next
 v
Item P002
 | next
 v
NULL
```

`head` 是指向第一個商品的指標。名稱與 ID 保存在 `Product` 中；`price == -1` 表示尚未定價。`first_batch` 指向最舊且仍有庫存的批次；沒有庫存時為 `NULL`，但商品節點仍保留。

`CartItem` 保存商品 ID 與數量，結帳時再用 ID 找目前的商品資料。同一台車重複 ADD 相同商品會累加數量，ADD 不預扣庫存，因此所有購物車共用同一份商品庫存。

`Totals` 分別累計營收、售出商品成本及贈品成本；利潤由三者相減取得。`Promo.active` 表示是否啟用促銷，`A`、`N` 、`B`、`P` 是指定的商品與購買門檻，折扣商品與原價百分比。

`store.c: append_batch()` 將新批次接在該商品的串列尾端，`take_stock()` 從 `first_batch` 開始扣貨，維持 FIFO。某批次用完時，先更新 `first_batch` 指向下一批，再釋放用完的節點。

QUIT 時，`main.c: main()` 呼叫 `free_all()` 釋放所有批次與商品，再呼叫 `free_all_carts()`，利用 `remove_cart()` 釋放每台車的品項與車本身。起點都接收回傳的 `NULL`。

## 3. Key Logic

### 3.1 IMPORT

`store.c: import()` 開檔後逐行讀取，每行交給 `parse_stock_line()`。解析時以 `strstr()` 找到 `###`、`@@@`、`&&&`，根據分隔符位置複製商品 ID 與名稱，再讀取數量及單位成本。名稱直接複製分隔符之間的內容，故前後空白及全部由空白組成的名稱都能保留。

`import()` 用 `find_product()` 查詢商品。商品已存在時只附加新批次；不存在時先建立 `price = -1` 的商品，再附加批次。

`main()` 的 `batches` 記錄最後使用的批次編號。`import()` 以此為起點，每讀一行就增加編號，並回傳本次新增的批次數；`main()` 再更新自己的 `batches`。不更新營收與成本累計。

### 3.2 CHECKOUT

`store.c: checkout()` 分成檢查與實際結帳兩階段。

1. 以 `find_cart()` 找到指定購物車指標，收進商品指標陣列，然後用 `qsort()` 與 `sort_cartitem_pid()` 依商品 ID 排序。
2. 按排序後的順序逐項檢查。每個商品先檢查售價，再以 `get_stock()` 檢查庫存。遇到第一個錯誤就印出訊息，呼叫 `remove_cart()` 關閉購物車並返回。不扣貨或更新累計金額。
3. 全部檢查通過後才進入計價與扣貨迴圈。若目前促銷有效，而且購物車中 A 的數量達到 N，B 的整行小計使用整數公式 `(price * qty * P + 50) / 100`。其他商品使用原價乘數量。收據仍顯示原始售價，折扣行另顯示百分比。
4. `take_stock()` 處理 FIFO。需求大於目前批次數量時，取完整批並繼續下一批；小於時，只減少該批剩餘數量；剛好用完時也立即移除該批。各次取貨數量乘以該批成本，合計後回傳在 `COST` 累加。
5. 購買扣貨完成後，可贈數量為 `TOTAL / 1000`。每送一份都重新呼叫 `pick_gift()`：收集已定價且仍有批次的商品，以 `sort_gift()` 比較「售價減最舊批次成本」，相同時比較商品 ID。選定後只呼叫一次 `take_stock(gift, 1)`，保存回傳成本供累加及輸出使用。
6. 找不到贈品時停止贈送。若一份都沒送出，印 `GIFT none`；有缺額時另外印 `GIFT_SHORT`。贈品不足不使結帳失敗。利潤為 `TOTAL - COST - gift_cost`，三項金額分別更新 `Totals` 的累計值，最後關閉購物車。

`store.c: query()` 先遍歷批次計算總庫存，再遍歷一次印出明細，讓總庫存先出現在表頭。`report()` 使用商品指標陣列排序，只列出有庫存的商品，並逐批計算 `qty * unit_cost` 的庫存價值，不修改串列內容。

### 3.3 SAVE and LOAD

`main.c: main()` 負責以 `"w"` 或 `"r"` 開檔，確認成功後才呼叫 `save()` 或 `load()`，完成後關檔。

`store.c: save()` 依序寫出 `NEXT_BATCH`、`PRODUCTS`、`PROMO`、`TOTALS`、`BATCHES`。它將全部商品指標收進陣列並依 ID 排序，包含未定價與售完商品；每個名稱獨立寫一行。批次總數透過逐商品、逐批次遍歷取得，再按商品 ID 與各自的 FIFO 順序輸出。購物車及衍生的 profit 不寫入存檔。

LOAD 成功開檔後，`main()` 先清空購物車，`store.c: load()` 再清除舊商品並還原五個區段：

1. 讀取 `NEXT_BATCH`，將 `main()` 的 `batches` 設為該值減一，讓下次 IMPORT 使用存檔指定的編號。
2. 按 `PRODUCTS` 的數量建立商品，使用尾端指標 `tail` 連接新節點，還原價格，包括 `-1`。
3. 讀取 `PROMO`。若為 0，`active` 就設為 0；若為 1，讀入 A、N、B、P。
4. 將 `TOTALS` 三個數值寫回 `Totals` 結構。
5. 按 `BATCHES` 的數量讀取資料，用 `find_product()` 找到所屬商品，以保存的編號呼叫 `create_batch()`，再用 `append_batch()` 依序接到尾端。

LOAD 用 `fgets()` 讀取每一行，再以 `sscanf()` 解析一般欄位。名稱整行讀取，只刪除 CR／LF，因此能保留名稱空白，也能處理存檔最後一行沒有換行的情況。

`load()` 使用 `int *batches` 和 `Product **product_head`，分別更新呼叫端的計數與商品串列起點；`main()` 傳入 `&batches` 和 `&head`。批次 ID 直接從存檔還原，不根據目前剩餘批次重新編號。

### 3.4 Error Handling

| Error | Detection location | 處理方式 |
| --- | --- | --- |
| `ERR NO_PRODUCT` | `store.c: set_price()`、`add()`、`query()` | `find_product()` 回傳 `NULL` 時輸出並返回。 |
| `ERR NO_CART` | `store.c: add()`、`checkout()` | 先檢查指定購物車是否存在，不存在就返回。 |
| `ERR NO_PRICE` | `store.c: checkout()` | 扣貨前發現 `price == -1`，輸出後關閉購物車。 |
| `ERR INSUFFICIENT <pid>` | `store.c: checkout()` | 在檢查迴圈發現庫存不足，輸出後關閉購物車。 |
| `ERR FILE_OPEN` | `store.c: import()`；`main.c` 的 SAVE／LOAD 分支 | `fopen()` 回傳 `NULL` 時輸出，繼續處理下一個指令。 |

`add()` 先呼叫 `find_cart()`，通過後才查詢商品，所以同時遇到不存在的購物車與商品時，只輸出 `ERR NO_CART`。`checkout()` 依商品 ID 排序後，對每一項先檢查價格、再檢查庫存，維持指定的錯誤優先順序。

LOAD 的開檔檢查位於所有清理操作之前，因此開檔失敗時，商品、批次、購物車、促銷、累計金額與批次計數都保持原狀。未定價商品可以被 ADD；庫存與價格留到 CHECKOUT 才檢查。售完商品的 QUERY 會顯示 `stock=0`。

## 4. Testing

使用的命令為：

```text
mingw32-make
gcc checker.c -o checker.exe
./checker
```

checker output:

```text
PASS P01
PASS P02
PASS P03
PASS P04
PASS P05
PASS P06
PASS P07
PASS P08
PASS P09
PASS P10

Result: 10 of 10 tests passed.
```

以下為開發期間與 Codex 協助建立、執行的補充測試；包含記憶體配置與釋放。

| # | What it checks | Result |
| --- | --- | --- |
| 1 | 購買唯一一件售價 1000、成本 100 的商品，結帳後沒有任何可用贈品。 | Pass；印出 `GIFT none`、`GIFT_SHORT 1`，利潤為 900。 |
| 2 | `free_all()` 處理空串列、零／單／多批次、多商品與重複清空。 | Pass；回傳 `NULL`，測試建立的節點皆釋放。 |
| 3 | QUIT 時仍有商品、批次、空購物車及有多個 item 的購物車。 | Pass；包含建立 9 個節點的案例，9 個節點皆釋放，最後印 `BYE`。 |
| 4 | LOAD 的名稱含前後空白、全空白，檔案最後一行沒有換行；重新 SAVE 比對。 | Pass；名稱與存檔內容一致。 |
| 5 | 已有商品、購物車與促銷時 LOAD 另一份資料，確認舊商品移除、舊車關閉、`PROMO 0` 覆蓋舊促銷，並還原累計金額。 | Pass；舊車結帳得到 `ERR NO_CART`，查詢舊商品得到 `ERR NO_PRODUCT`。 |
| 6 | 載入批次 #7、#12 等資料，且 `NEXT_BATCH` 為 40；再次 IMPORT。 | Pass；原批次 ID 與 FIFO 順序保留，新批次為 #40，再次 SAVE 的下一編號為 41。 |
| 7 | 重複 LOAD，並載入沒有剩餘批次、`NEXT_BATCH` 為 80 的資料後 IMPORT。 | Pass；新批次使用 #80。對應測試配置 11 個節點，全部釋放。 |
| 8 | LOAD 不存在的檔案，比對失敗前後的 SAVE，並對原有購物車 CHECKOUT。 | Pass；兩份存檔相同，原購物車仍可結帳。對應測試配置 8 個節點，全部釋放。 |

Known issues: None known.

## 5. Problems and Fixes

### Problem 1: Command Arguments

- **Problem:** 一開始不確定如何正確取得 PRICE 等指令後面的參數。
- **Cause:** 嘗試用固定字元位置取得 pid 與 price，但 ID 長度不固定；自行逐字掃描時也曾把狀態變數放進迴圈，造成每輪重新初始化。
- **Fix:** 在 `main.c: main()` 中以 `strtok()` 取得各參數，再以 `atoi()` 轉換數值。SAVE 曾用整行 `strcmp(line, "SAVE")`，導致帶檔名的指令無法進入分支，後來改為先辨識指令再解析檔名。

### Problem 2: REPORT Sorting

- **Problem:** REPORT 最初按匯入順序輸出商品，沒有符合 ID 順序。
- **Cause:** 商品 linked list 的順序由建立時間決定，走訪串列不會自動排序。
- **Fix:** 在 `store.c: report()` 建立商品指標陣列，使用 `qsort()` 與 `sort_pid()` 排序。比較函式收到的是「陣列元素的地址」，元素本身又是 `Product *`，因此使用 `*(Product *const *)a` 取得商品指標，再比較 pid。這個方法也用於收據品項與 SAVE，不必改動原串列的 `next`。之後CHECKOUT也用相同方法解決。


### Problem 3: Linked List Cleanup

- **Problem:** 釋放批次時曾讀取 `NULL->next`，清空商品後也曾回傳已釋放節點的地址。
- **Cause:** 最後一個批次的下一個位置已是 `NULL`，卻繼續存取其 `next`；`free()` 也不會自動將原本的指標變成 `NULL`。
- **Fix:** 在 `store.c: free_all()` 中先保存下一個節點，再釋放目前節點並前進；全部清除後回傳 `NULL`，由 `main()` 接收並更新 `head`。購物車以 `free_all_carts()` 反覆呼叫 `remove_cart()` 清空。


### Problem 4: LOAD Parameters and State Replacement

- **Problem:** 原本的 `load(FILE *in, int batches, Product *product_head, ...)` 無法把新的計數與串列起點傳回 `main()`。
- **Cause:** `batches` 和 `product_head` 都是傳入值的副本；在函式內重新指定它們，不會改變呼叫端的變數。
- **Fix:** 將參數改為 `int *batches` 與 `Product **product_head`，呼叫時傳入地址。LOAD 按區段重建節點，以完整一行讀取名稱，還原批次 ID，並將下一編號減一後寫回 `batches`。

## 6. AI Usage

| Item | Content |
| --- | --- |
| AI tools used | ChatGPT／Codex |
| Overall amount | 開發期間持續進行多輪問答，涵蓋翻譯、理解題意、linked list、指標、函式逐步除錯；完成一個步驟(函式)後，請 AI 檢查。主要程式由我逐步撰寫並依回饋修改。本報告文字也由 AI 依原範本、實際程式與對話中的測試紀錄協助整理。並自行修改整理。 |

| # | What you used it for | What you adopted, changed or rejected | How you verified it |
| --- | --- | --- | --- |
| 1 | 理解作業規格、輸入方式、商品與批次的 linked list 關係。 | 採用逐步拆解及示意圖，以 assignment.pdf 為規格依據，將商品、批次與購物車分開設計。 | 對照作業章節、公開測資與自己的結構定義。 |
| 2 | 驗證指標傳遞、排序與記憶體釋放。 | 由 Codex 協助確認程式內部記憶體、節點配置與釋放是否正確。 | 反覆編譯、執行指令。 |
| 3 | 檢查 CHECKOUT、促銷、FIFO、贈品與 SAVE 的錯誤。 | 依回饋修正檢查順序、整數四捨五入、重複扣貨、成本與缺額輸出，以及檔案格式和批次遍歷。 | 比對 expected_output、expected_files，並執行第 4 節所列補充案例。 |
| 4 | 整理本報告。 | 採用 AI 根據原本的 report copy、現有程式與除錯紀錄整理的文字，保留基本資料與範本章節，補充直接使用 AI 程式碼的範圍。 | 整理時核對函式名稱、實作流程及實際測試輸出；沒有將未執行的隱藏測資或 Linux 測試寫成已通過。 |
| 5 | 協助建立與執行測試。 | 採用公開 checker 結果與暫存測試程式的觀察，區分公開測資及自行設計的補充案例。 | Codex 在暫存副本執行並記錄結果；第 4 節列出輸出比對與記憶體追蹤結果。 |
****


