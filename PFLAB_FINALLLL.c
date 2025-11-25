// Complete Supermarket System with Dynamic Inventory, Loyalty, Sectors, and Daily History

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define MAX_LOYALTY_CUSTOMERS 1000
#define INVENTORY_FILE "inventory.txt"
#define LOYALTY_FILE "LoyaltyCustomers.txt"
#define SALES_FILE "sales.txt"

// -------------------- Structures --------------------

typedef struct {
    int id;
    int quantity;
    int price;
    char name[50];
    char sector[20]; //Field for sector/category name
} Product;

// Structure to temporarily hold cart items for invoice generation
typedef struct {
    int id;
    int quantity;
    int unitPrice;
    char name[50];
    char sector[20];
    float itemSubtotal;
} CartItem;

// Loyalty customer structure
typedef struct LoyaltyCustomerInfo {
    int UserID;       // 4-digit unique user ID
    int UserPIN;      // 6-digit PIN
    int Points;       // Loyalty points balance
    char Name[40];    // Customer name
} LCI;

// Transaction history structure
typedef struct {
    int id;
    int quantity;
    int unitPrice;
    char name[50];
    char sector[20];
    float subtotal;
} TransactionItem;

typedef struct {
    char dateTime[32];
    char customerName[50];
    char CNIC[14];
    float totalPaid;
    int numItems;
    TransactionItem items[50]; // can store up to 50 items per transaction
} TransactionRecord;


// -------------------- Globals --------------------

// dynamic memory
Product *inventory = NULL;
int numProducts = 0;

// fixed size array for loyalty for now
LCI LoyaltyCustomer[MAX_LOYALTY_CUSTOMERS];
int numCustomers = 0;

// Sale & user info which are shared variables
char CNIC[14] = {0};  
char salesUserName[50] = "";     // name of the logged-in sales user
char customerName[50] = "";      // name of the current customer during checkout

// dynamic Cart storage
CartItem *cartItems = NULL;
int numCartItems = 0;

// Daily Transaction History
TransactionRecord dailyTransactions[100]; 
int transactionCount = 0;

// -------------------- Function Prototypes --------------------
void askCustomerInfo();
void saveInventory();
void SaveAllLoyaltyCustomersToFile();
void resetCustomerSession();
int postCheckoutPrompt();
void displayInvoice(float subtotal, float totalDiscount, float finalTotal, int loyaltyIndex, const char *voucher);
void addProductDynamic(int id, const char *prodName, const char *prodSector, int quantity, int price);
void addOrUpdateProduct(int id, const char *prodName, const char *prodSector, int quantityToAdd, int price);
int cartAndCheckoutFlow();
void recordDailyTransaction(float finalTotal);
void displayTransactionHistory();
void displayInventoryBySector();


// -------------------- Date/Time & Files --------------------

static void currentDateTime(char *buffer, size_t len) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    if (tm_info) strftime(buffer, len, "%Y-%m-%d_%H:%M:%S", tm_info);
    else strncpy(buffer, "unknown_time", len);
}

// -------------------- load/save using dynamic array --------------------

// Load inventory from inventory file. If missing, create default inventory with names and sectors.
void loadInventory() {
    FILE *fp = fopen(INVENTORY_FILE, "r");
    if (!fp) {
        // create default inventory with names and sectors
        numProducts = 14;
        inventory = malloc(numProducts * sizeof(Product));
        if (!inventory) {
            printf("Memory allocation failed for inventory.\n");
            exit(1);
        }

        // Default products based on your list and suggested sectors
        const char *defaultNames[14] = {
            "IceCream", "Milk", "Bread", "Eggs", "Butter",
            "Cheese", "Chocolate", "Juice", "Rice", "Pasta",
            "LED Nightlight bulb", "Starwars Light saber", "62watt lightning charger", "Electric Grill"
        };
        const char *defaultSectors[14] = {
            "Frozen", "Dairy", "Bakery", "Dairy", "Dairy",
            "Dairy", "Snacks", "Beverage", "Grains", "Grains",
            "Home appliances", "Toy", "Electronics", "Machinery"
        };
        int defaultCodes[14] = {100,101,102,103,104,105,106,107,108,109,110,111,112,113};
        int defaultQty[14]   = {15,20,10,30,12,8,25,18,22,6,23,16,11,3};
        int defaultPrice[14] = {150,55,60,65,70,75,80,85,90,95,163,244,3799,26780};

        for (int i = 0; i < numProducts; i++) {
            inventory[i].id = defaultCodes[i];
            inventory[i].quantity = defaultQty[i];
            inventory[i].price = defaultPrice[i];
            strncpy(inventory[i].name, defaultNames[i], sizeof(inventory[i].name)-1);
            strncpy(inventory[i].sector, defaultSectors[i], sizeof(inventory[i].sector)-1);
            inventory[i].name[sizeof(inventory[i].name)-1] = '\0';
            inventory[i].sector[sizeof(inventory[i].sector)-1] = '\0';
        }

        // Save default inventory with new format
        FILE *w = fopen(INVENTORY_FILE, "w");
        if (w) {
            for (int i = 0; i < numProducts; i++)
                // new format ID Name Sector Quantity Price
                fprintf(w, "%d %s %s %d %d\n",
                         inventory[i].id, inventory[i].name, inventory[i].sector,
                         inventory[i].quantity, inventory[i].price);
            fclose(w);
        }
        return;
    }

    // Read file content into dynamic inventory
    inventory = NULL;
    numProducts = 0;
    int id, qty, price;
    char name[50], sector[20];
    
    // Read file content via format ID Name Sector Quantity Price
    while (fscanf(fp, "%d %49s %19s %d %d", &id, name, sector, &qty, &price) == 5) {
        Product *tmp = realloc(inventory, (numProducts + 1) * sizeof(Product));
        if (!tmp) {
            printf("Memory allocation failed while loading inventory.\n");
            fclose(fp);
            exit(1);
        }
        inventory = tmp;
        inventory[numProducts].id = id;
        inventory[numProducts].quantity = qty;
        inventory[numProducts].price = price;
        strncpy(inventory[numProducts].name, name, sizeof(inventory[numProducts].name)-1);
        strncpy(inventory[numProducts].sector, sector, sizeof(inventory[numProducts].sector)-1);
        inventory[numProducts].name[sizeof(inventory[numProducts].name)-1] = '\0';
        inventory[numProducts].sector[sizeof(inventory[numProducts].sector)-1] = '\0';
        numProducts++;
    }
    fclose(fp);
}

// Overwrite inventory, now including names and sectors
void saveInventory() {
    FILE *fp = fopen(INVENTORY_FILE, "w");
    if (!fp) {
        printf("Error: could not save inventory.\n");
        return;
    }
    for (int i = 0; i < numProducts; i++) {
        // fromat ID Name Sector Quantity Price
        fprintf(fp, "%d %s %s %d %d\n",
                 inventory[i].id, inventory[i].name, inventory[i].sector,
                 inventory[i].quantity, inventory[i].price);
    }
    fclose(fp);
}

// Helper to add product dynamically
void addProductDynamic(int id, const char *prodName, const char *prodSector, int quantity, int price) {
    Product *tmp = realloc(inventory, (numProducts + 1) * sizeof(Product));
    if (!tmp) {
        printf("Memory allocation failed while adding product.\n");
        return;
    }
    inventory = tmp;
    strncpy(inventory[numProducts].name, prodName, sizeof(inventory[numProducts].name)-1);
    strncpy(inventory[numProducts].sector, prodSector, sizeof(inventory[numProducts].sector)-1);
    inventory[numProducts].name[sizeof(inventory[numProducts].name)-1] = '\0';
    inventory[numProducts].sector[sizeof(inventory[numProducts].sector)-1] = '\0';
    inventory[numProducts].id = id;
    inventory[numProducts].quantity = quantity;
    inventory[numProducts].price = price;
    numProducts++;
}

// Add a new product or update existing product in inventory
int findInventoryIndexById(int id) {
    for (int i = 0; i < numProducts; i++)
        {
            if (inventory[i].id == id) 
            {
            return i;
            }
        }
    return -1;
}

void addOrUpdateProduct(int id, const char *prodName, const char *prodSector, int quantityToAdd, int price) {
    int idx = findInventoryIndexById(id);
    if (idx != -1) {
        //update quantity and price
        inventory[idx].quantity += quantityToAdd;
        inventory[idx].price = price; 
        //The name and sector are intentionally NOT updated to avoid accidental changes.
        printf("Updated existing product. New quantity: %d, New price: %d\n",
                 inventory[idx].quantity, inventory[idx].price);
    } else {
        //add dynamically
        addProductDynamic(id, prodName, prodSector, quantityToAdd, price);
        printf("Added new product with code %d\n", id);
    }
    saveInventory(); // ensure changes persist
}



// Display inventory nicely
void displayInventoryTable() {
    if (numProducts == 0) {
        printf("Inventory is empty.\n");
        return;
    }

    // Determine column widths dynamically
    int nameWidth = 4;    // minimum width for "Name"
    int sectorWidth = 6;  // minimum width for "Sector"

    for (int i = 0; i < numProducts; i++) {
        int lenName = strlen(inventory[i].name);
        int lenSector = strlen(inventory[i].sector);
        if (lenName > nameWidth) nameWidth = lenName;
        if (lenSector > sectorWidth) sectorWidth = lenSector;
    }

    // Add a little padding
    nameWidth += 2;
    sectorWidth += 2;

    printf("----------------------------------------------------------------------\n");
    printf("%-5s %-*s %-*s %-10s %-6s\n","Code", nameWidth, "Name", sectorWidth, "Sector", "Quantity", "Price");
    printf("----------------------------------------------------------------------\n");

    for (int i = 0; i < numProducts; i++) {
        printf("%-5d %-*s %-*s %-10d %-6d\n",
               inventory[i].id,
               nameWidth, inventory[i].name,
               sectorWidth, inventory[i].sector,
               inventory[i].quantity,
               inventory[i].price);
    }
    printf("----------------------------------------------------------------------\n");
}


void displayInventoryBySector() {
    char targetSector[20];
    int found = 0;
    
    printf("\nEnter sector to display (e.g., Dairy, Frozen, Bakery): ");
    fgets(targetSector, sizeof(targetSector), stdin);
    targetSector[strcspn(targetSector, "\n")] = 0;

    printf("\nInventory in sector: %s\n", targetSector);
    printf("----------------------------------------------------------------------\n");
    printf("%-5s %-20s %-10s %-10s %-6s\n", "Code", "Name", "Sector", "Quantity", "Price");
    printf("----------------------------------------------------------------------\n");
    int sectorWidth = 15;
    for (int i = 0; i < numProducts; i++) {
        if (strcmp(inventory[i].sector, targetSector) == 0) {
            
         printf("%-5d %-25s %-*s %-10d %-6d\n",
         inventory[i].id,
         inventory[i].name,
         sectorWidth, inventory[i].sector,
         inventory[i].quantity,
         inventory[i].price);

            found = 1;
        }
    }
    
    if (!found) {
        printf("No products found in sector '%s'.\n", targetSector);
    }
    printf("----------------------------------------------------------------------\n");
}


// -------------------- Sales records --------------------
// Append sale entry
void saveSale(const char *custName, const char *custCNIC, float finalTotal, int loyaltyUsed, const char *voucherCode){
    FILE *fp = fopen(SALES_FILE, "a");
    if (!fp) {
        printf("Warning: could not save sale.\n");
        return;
    }
    char timestr[32];
    currentDateTime(timestr, sizeof(timestr));
   fprintf(fp, "%s %s %.2f %d %s %s\n",
        custName, custCNIC, finalTotal, loyaltyUsed,
        (voucherCode && voucherCode[0] != '\0') ? voucherCode : "-", timestr);
    fclose(fp);
}

//Record a transaction in the in-memory daily log
void recordDailyTransaction(float finalTotal) {
    if (transactionCount >= 100) {
        printf("Warning: Daily transaction log is full (Max 100).\n");
        return;
    }

    currentDateTime(dailyTransactions[transactionCount].dateTime, sizeof(dailyTransactions[transactionCount].dateTime));
    strncpy(dailyTransactions[transactionCount].customerName, customerName, sizeof(dailyTransactions[transactionCount].customerName)-1);
    strncpy(dailyTransactions[transactionCount].CNIC, CNIC, sizeof(dailyTransactions[transactionCount].CNIC)-1);
    dailyTransactions[transactionCount].CNIC[sizeof(dailyTransactions[transactionCount].CNIC)-1] = '\0';

    dailyTransactions[transactionCount].totalPaid = finalTotal;
    dailyTransactions[transactionCount].numItems = numCartItems;

    for (int i = 0; i < numCartItems; i++) {
        dailyTransactions[transactionCount].items[i].id = cartItems[i].id;
        dailyTransactions[transactionCount].items[i].quantity = cartItems[i].quantity;
        dailyTransactions[transactionCount].items[i].unitPrice = cartItems[i].unitPrice;
        strncpy(dailyTransactions[transactionCount].items[i].name, cartItems[i].name, sizeof(dailyTransactions[transactionCount].items[i].name)-1);
        strncpy(dailyTransactions[transactionCount].items[i].sector, cartItems[i].sector, sizeof(dailyTransactions[transactionCount].items[i].sector)-1);
        dailyTransactions[transactionCount].items[i].subtotal = cartItems[i].itemSubtotal;
    }

    transactionCount++;
}




//Display the list of transactions for the current session
void showTransactionHistoryMenu() {
    FILE *fp = fopen(SALES_FILE, "r");
    if (!fp) {
        printf("No transaction history found.\n");
        return;
    }

    int option;
    printf("1. Today's Transactions\n");
    printf("2. All Transactions\n");
    printf("3. Search by CNIC\n");
    printf("Choose an option: ");
    scanf("%d", &option);
    getchar();

    char cnicSearch[20] = "";
    if (option == 3) {
        printf("Enter CNIC to search: ");
        fgets(cnicSearch, sizeof(cnicSearch), stdin);
        cnicSearch[strcspn(cnicSearch, "\n")] = 0;
    }

    // Get today's date
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    char todayStr[11]; // yyyy-mm-dd
    sprintf(todayStr, "%04d-%02d-%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);

    char line[256];
    int inTransaction = 0;
    int printTransaction = 0;

    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "--- Transaction ---", 18) == 0) {
            inTransaction = 1;
            printTransaction = 0; // decide if we print this transaction

            // Peek next line for customer info
            char header[256];
            if (fgets(header, sizeof(header), fp)) {
                if (option == 1) { // today's transactions
                    if (strstr(header, todayStr))
                        printTransaction = 1;
                } else if (option == 2) { // all transactions
                    printTransaction = 1;
                } else if (option == 3) { // CNIC search
                    if (strstr(header, cnicSearch))
                        printTransaction = 1;
                }

                if (printTransaction) {
                    printf("%s", line);      //Transaction
                    printf("%s", header);    // Customer info
                }
            }
        } else if (inTransaction && printTransaction) {
            // Print everything inside the transaction until next transaction or EOF
            printf("%s", line);
        } else if (strncmp(line, "--- Transaction ---", 18) != 0) {
            inTransaction = 0; // outside transaction
        }
    }

    fclose(fp);
}




void saveTransactionToFile(TransactionRecord *tr) {
    FILE *fp = fopen(SALES_FILE, "a");
    if (!fp) {
        printf("Error opening sales file.\n");
        return;
    }

    fprintf(fp, "\n--- Transaction ---\n");
    fprintf(fp, "Customer: %s | CNIC: %s | Date/Time: %s | Total Paid: %.2f\n",tr->customerName, tr->CNIC, tr->dateTime, tr->totalPaid);
    fprintf(fp, "-----------------------------------------------------------\n");
    fprintf(fp, "%-5s %-20s %-6s %-8s %-8s\n", "Code", "Item", "Qty", "Price", "Total");
    fprintf(fp, "-----------------------------------------------------------\n");

    for (int i = 0; i < tr->numItems; i++) {
        TransactionItem *item = &tr->items[i];
        fprintf(fp, "%-5d %-20s %-6d %-8d %-8.2f\n",item->id, item->name, item->quantity, item->unitPrice, item->subtotal);
    }

    fprintf(fp, "-----------------------------------------------------------\n");
    fclose(fp);
}



// -------------------- load/save and operations --------------------

void LoadLoyaltyCustomersFromFile() {
    FILE *fp = fopen(LOYALTY_FILE, "r");
    if (!fp) {
        numCustomers = 0;
        return;
    }
    numCustomers = 0;
    while (numCustomers < MAX_LOYALTY_CUSTOMERS &&
           fscanf(fp, " %[^\n]\n%d\n%d\n%d\n",
                  LoyaltyCustomer[numCustomers].Name,&LoyaltyCustomer[numCustomers].UserID,&LoyaltyCustomer[numCustomers].UserPIN,
                  &LoyaltyCustomer[numCustomers].Points) == 4) {
        numCustomers++;
    }
    fclose(fp);
}

void SaveAllLoyaltyCustomersToFile() {
    FILE *fp = fopen(LOYALTY_FILE, "w");
    if (!fp) {
        printf("Error: cannot save loyalty file!\n");
        return;
    }
    for (int i = 0; i < numCustomers; i++) {
        fprintf(fp, "%s\n%d\n%d\n%d\n",LoyaltyCustomer[i].Name,LoyaltyCustomer[i].UserID,LoyaltyCustomer[i].UserPIN,LoyaltyCustomer[i].Points);
    }
    fclose(fp);
}

void SaveNewLoyaltyCustomer(char name[], int UserID, int UserPIN) {
    if (numCustomers >= MAX_LOYALTY_CUSTOMERS) {
        printf("Cannot add new loyalty customer: limit reached.\n");
        return;
    }
    strncpy(LoyaltyCustomer[numCustomers].Name, name, sizeof(LoyaltyCustomer[numCustomers].Name)-1);
    LoyaltyCustomer[numCustomers].Name[sizeof(LoyaltyCustomer[numCustomers].Name)-1] = '\0';
    LoyaltyCustomer[numCustomers].UserID = UserID;
    LoyaltyCustomer[numCustomers].UserPIN = UserPIN;
    LoyaltyCustomer[numCustomers].Points = 0;
    numCustomers++;
    SaveAllLoyaltyCustomersToFile();
    printf("New loyalty user added successfully. Welcome, %s!\n", name);
}

int GetLoyaltyCustomerIndex(int UserID, int UserPIN) {
    for (int i = 0; i < numCustomers; i++) {
        if (LoyaltyCustomer[i].UserID == UserID && LoyaltyCustomer[i].UserPIN == UserPIN)
            return i;
    }
    return -1;
}

void UpdateLoyaltyPointsByIndex(int index, int pointsDelta) {
    if (index < 0 || index >= numCustomers) return;
    LoyaltyCustomer[index].Points += pointsDelta;
    if (LoyaltyCustomer[index].Points < 0) LoyaltyCustomer[index].Points = 0;
    SaveAllLoyaltyCustomersToFile();
}

int LoyaltyLoginInteractive() {
    int Option, UserID, UserPIN;
    char nameBuf[40];
    int attempts;

    LoadLoyaltyCustomersFromFile(); 

    printf("Do you have a loyalty card? Press 1 for yes, 0 for no: ");
    if (scanf("%d", &Option) != 1) { 
        while(getchar()!='\n');
         return -1; }
    while(getchar() != '\n');

    if (Option == 0) {
        printf("You don't have a loyalty card. Do you want to create one now? (1=yes 0=no): ");
        int createNow;
        if (scanf("%d", &createNow) == 1 && createNow == 1) {
            while(getchar() != '\n');
            printf("Enter customer name: ");
            fgets(nameBuf, sizeof(nameBuf), stdin);
            nameBuf[strcspn(nameBuf, "\n")] = 0;

            printf("Enter a 4-digit UserID: ");
            scanf("%d", &UserID);
            printf("Enter a 6-digit UserPIN: ");
            scanf("%d", &UserPIN);
            while(getchar() != '\n');

            SaveNewLoyaltyCustomer(nameBuf, UserID, UserPIN);
            return GetLoyaltyCustomerIndex(UserID, UserPIN);
        } else {
            return -1;
        }
    } 
    else if (Option == 1) {
        attempts = 3;
        while (attempts > 0) {
            printf("Enter your UserID and 6-digit PIN separated by space: ");
            if (scanf("%d %d", &UserID, &UserPIN) != 2) { 
                while(getchar()!='\n');
                 attempts--;
                  continue; }
            while(getchar() != '\n');

            int idx = GetLoyaltyCustomerIndex(UserID, UserPIN);
            if (idx != -1) {
                printf("Welcome back %s! You have %d points.\n", LoyaltyCustomer[idx].Name, LoyaltyCustomer[idx].Points);
                return idx;
            } else {
                attempts--;
                if (attempts > 0) printf("User not found or incorrect PIN. Attempts left: %d\n", attempts);
            }
        }

        printf("Failed to log in after 3 attempts.\n");
        printf("Do you want to create a new loyalty card? (1=yes 0=no): ");
        int createNow;
        if (scanf("%d", &createNow) == 1 && createNow == 1) {
            while(getchar() != '\n');
            printf("Enter customer name: ");
            fgets(nameBuf, sizeof(nameBuf), stdin);
            nameBuf[strcspn(nameBuf, "\n")] = 0;

            printf("Enter a 4-digit UserID: ");
            scanf("%d", &UserID);
            printf("Enter a 6-digit UserPIN: ");
            scanf("%d", &UserPIN);
            while(getchar() != '\n');

            SaveNewLoyaltyCustomer(nameBuf, UserID, UserPIN);
            return GetLoyaltyCustomerIndex(UserID, UserPIN);
        } else {
            return -1;
        }
    }
    return -1;
}

float RedeemPointsByIndex(float billAmount, int loyaltyIndex) {
    if (loyaltyIndex < 0 || loyaltyIndex >= numCustomers) return billAmount;

    int pointsAvailable = LoyaltyCustomer[loyaltyIndex].Points;
    if (pointsAvailable <= 0) {
        printf("No loyalty points available.\n");
        return billAmount;
    }

    float maxDiscount = pointsAvailable * 2.5f;
    float appliedDiscount;
    int pointsUsed;

    if (maxDiscount >= billAmount) {
        appliedDiscount = billAmount;
        pointsUsed = (int)(billAmount / 2.5f + 0.000001f);
        if (pointsUsed > pointsAvailable) pointsUsed = pointsAvailable;
    } else {
        appliedDiscount = maxDiscount;
        pointsUsed = pointsAvailable;
    }

    LoyaltyCustomer[loyaltyIndex].Points -= pointsUsed;
    if (LoyaltyCustomer[loyaltyIndex].Points < 0) LoyaltyCustomer[loyaltyIndex].Points = 0;
    SaveAllLoyaltyCustomersToFile();

    float remaining = billAmount - appliedDiscount;
    printf("%s used %d points -> discount %.2f PKR. Remaining bill: %.2f PKR. Remaining points: %d\n",
           LoyaltyCustomer[loyaltyIndex].Name, pointsUsed, appliedDiscount, remaining, LoyaltyCustomer[loyaltyIndex].Points);

    return remaining;
}

void AwardPointsByIndex(float amountPaid, int loyaltyIndex) {
    if (loyaltyIndex < 0 || loyaltyIndex >= numCustomers) return;
    int pointsEarned = (int)(amountPaid / 3.0f);
    if (pointsEarned <= 0) return;
    LoyaltyCustomer[loyaltyIndex].Points += pointsEarned;
    SaveAllLoyaltyCustomersToFile();
    printf("%s earned %d points. New balance: %d\n",LoyaltyCustomer[loyaltyIndex].Name, pointsEarned, LoyaltyCustomer[loyaltyIndex].Points);
}

// -------------------- Sales user verification --------------------
// We keep a single salesUserLogin that authenticates the cashier
int salesUserLogin() {
    char id[32];
    char pass[32];
    int validCount = 3;
    const char validIDs[3][20] = {"25K-2541", "25K-2534", "25K-2515"};
    const char validPass[3][20] = {"K252541", "K252534", "K252515"};
    const char assignedNames[3][50] = {"Muhammad Hanaan", "Muhammad Yousuf", "Muhammad Zaheer"};

    printf("Enter Sales User ID: ");
    if (!fgets(id, sizeof(id), stdin)) return 0;
    id[strcspn(id, "\n")] = 0;

    printf("Enter Password: ");
    if (!fgets(pass, sizeof(pass), stdin)) return 0;
    pass[strcspn(pass, "\n")] = 0;

    for (int i = 0; i < validCount; i++) {
        if (strcmp(id, validIDs[i]) == 0 && strcmp(pass, validPass[i]) == 0) {
            strncpy(salesUserName, assignedNames[i], sizeof(salesUserName)-1);
            salesUserName[sizeof(salesUserName)-1] = '\0';
            printf("Welcome, %s! Have a good shift.\n", salesUserName);
            return 1;
        }
    }
    printf("Invalid sales user credentials.\n");
    return 0;
}

// -------------------- User/customer info --------------------

void askCustomerInfo() {
    char tempName[50];
    char tempCnic[20];

    while (1) {
        int valid = 1;
        printf("Enter CNIC (13 digits): ");
        scanf("%13s", tempCnic);
        while(getchar() != '\n');

        if (strlen(tempCnic) != 13) {
            printf("Invalid CNIC length. Must be 13 digits.\n");
            continue;
        }

        for (int i = 0; i < 13; i++) {
            if (!isdigit(tempCnic[i])) {
                valid = 0;
                break;
            }
        }
        if (!valid) {
            printf("CNIC can only contain digits (0-9). Try again.\n");
            continue;
        }

        printf("Enter Customer Name: ");
        fgets(tempName, sizeof(tempName), stdin);
        tempName[strcspn(tempName, "\n")] = 0;

        // Open sales.txt and scan for CNIC conflicts
        FILE *fp = fopen(SALES_FILE, "r");
        if (fp) {
            char line[256];
            int conflict = 0;
            while (fgets(line, sizeof(line), fp)) {
                if (strncmp(line, "Customer:", 9) == 0) {
                    char pastName[50], pastCnic[14];
                    if (sscanf(line, "Customer: %49[^|]| CNIC: %13s", pastName, pastCnic) == 2) {
                        // Trim trailing spaces
                        pastName[strcspn(pastName, " \t\n")] = 0;
                        pastCnic[strcspn(pastCnic, " \t\n")] = 0;

                        if (strcmp(pastCnic, tempCnic) == 0 && strcmp(pastName, tempName) != 0) {
                            conflict = 1;
                            break;
                        }
                    }
                }
            }
            fclose(fp);

            if (conflict) {
                printf("ERROR: This CNIC has already been used with a different name. Try again.\n");
                continue;
            }
        }

        // Save globally
        strcpy(CNIC, tempCnic);
        strcpy(customerName, tempName);
        break;
    }
}




// -------------------- Session Management --------------------

void resetCustomerSession() {
    // 1. Reset global customer info
    CNIC[14] = ' ';
    customerName[0] = '\0';
    
    // 2. Clear dynamic cart memory
    if (cartItems) {
        free(cartItems);
        cartItems = NULL;
    }
    numCartItems = 0;
    
    printf("Customer data cleared.\n");
}

// -------------------- Checkout Prompt --------------------
// Returns: 1 for New Customer, 2 for Main Menu, 0 for Exit
int postCheckoutPrompt() {
    int choice;
    printf("\n--------------------------------------------------\n");
    printf("Checkout Complete. What's next?\n");
    printf("1. Start a new transaction \n");
    printf("2. Go to Main Menu \n");
    printf("0. Exit Program\n");
    printf("Enter choice: ");
    if (scanf("%d", &choice) != 1) { 
        while(getchar()!='\n'); 
        return 2; 
    }
    while(getchar() != '\n');
    
    if (choice == 1) return 1;
    if (choice == 0) return 0;
    return 2;
}

// -------------------- Cart + Checkout flow Helpers --------------------

float addItemToCartInteractive() {
    int prodId, qty;
    printf("Enter product code: ");
    if (scanf("%d", &prodId) != 1) { while(getchar()!='\n'); return 0.0f; }
    while(getchar()!='\n');

    int idx = findInventoryIndexById(prodId);
    if (idx == -1) {
        printf("Product code not found.\n");
        return 0.0f;
    }

    printf("Enter quantity: ");
    if (scanf("%d", &qty) != 1) { while(getchar()!='\n'); return 0.0f; }
    while(getchar()!='\n');

    if (qty <= 0) { printf("Invalid quantity.\n"); return 0.0f; }
    if (qty > inventory[idx].quantity) {
        printf("Not enough stock. Available: %d\n", inventory[idx].quantity);
        return 0.0f;
    }

    float itemTotal = (float)inventory[idx].price * qty;
    
    // Record item in dynamic cartItems array
    CartItem *tmp = realloc(cartItems, (numCartItems + 1) * sizeof(CartItem));
    if (!tmp) {
        printf("Error: Cart memory allocation failed. Cannot add item.\n");
        return 0.0f;
    }
    cartItems = tmp;
    cartItems[numCartItems].id = prodId;
    cartItems[numCartItems].quantity = qty;
    cartItems[numCartItems].unitPrice = inventory[idx].price;
    strncpy(cartItems[numCartItems].name, inventory[idx].name, sizeof(cartItems[numCartItems].name)-1);
    strncpy(cartItems[numCartItems].sector, inventory[idx].sector, sizeof(cartItems[numCartItems].sector)-1);
    cartItems[numCartItems].name[sizeof(cartItems[numCartItems].name)-1] = '\0';
    cartItems[numCartItems].sector[sizeof(cartItems[numCartItems].sector)-1] = '\0';
    cartItems[numCartItems].itemSubtotal = itemTotal;
    numCartItems++;

    inventory[idx].quantity -= qty; // update inventory in memory
    printf("Added %d x %s to cart. Item total: %.2f\n", qty, inventory[idx].name, itemTotal);
    return itemTotal;
}

// -------------------- Invoice Display --------------------
void displayInvoice(float subtotal, float totalDiscount, float finalTotal,int loyaltyIndex, const char *voucher) 
{
    printf("\n==================== SUPERMARKET RECEIPT ====================\n");
    printf("Cashier: %s\n", salesUserName);
    printf("Customer: %s\n", customerName);
    printf("CNIC: %s\n", CNIC);

    char timestr[32];
    currentDateTime(timestr, sizeof(timestr));
    printf("Date/Time: %s\n", timestr);

    printf("--------------------------------------------------------------\n");
    printf("%-5s %-20s %-6s %-8s %-8s\n", "Code", "Item", "Qty", "Price", "Total");
    printf("--------------------------------------------------------------\n");

    for (int i = 0; i < numCartItems; i++) {
        printf("%-5d %-20s %-6d %-8d %-8.2f\n",
               cartItems[i].id,
               cartItems[i].name,
               cartItems[i].quantity,
               cartItems[i].unitPrice,
               cartItems[i].itemSubtotal);
    }

    printf("--------------------------------------------------------------\n");
    printf("SUBTOTAL: %.2f\n", subtotal);

    if (totalDiscount > 0)
        printf("DISCOUNT: -%.2f\n", totalDiscount);

    if (voucher && voucher[0] != '\0')
        printf("Voucher Applied: %s\n", voucher);

    printf("TOTAL PAYABLE: %.2f\n", finalTotal);

    if (loyaltyIndex != -1) {
        printf("Remaining Loyalty Points: %d\n", LoyaltyCustomer[loyaltyIndex].Points);
    }

    printf("==============================================================\n\n");
}


// Simple menu-driven cart and checkout logic
int cartAndCheckoutFlow() {

    float cartSubtotal = 0.0f; 
    float cartTotal = 0.0f; 
    int loyaltyIndex = -1;
    int useVoucher = 0;
    char voucherStr[32] = "";

    while (1) {
        printf("\nCart Menu: 1=Add item 0=Proceed to checkout\nChoose: ");
        int opt;
        if (scanf("%d", &opt) != 1) { while(getchar()!='\n'); break; }
        while(getchar()!='\n');
        if (opt == 0) break;
        if (opt == 1) {
            float itemTotal = addItemToCartInteractive();
            cartSubtotal += itemTotal;
            printf("Cart subtotal: %.2f\n", cartSubtotal);
        } else {
            printf("Invalid option.\n");
        }
    }

    if (cartSubtotal <= 0.0f) {
        printf("No items in cart.\n");
        resetCustomerSession();
        return 2; 
    } else{
        // Ask customer info only at checkout
        askCustomerInfo();
    }
    
    cartTotal = cartSubtotal; 

    printf("\nYour subtotal bill is: %.2f\n", cartTotal);

    //ask for loyalty and possibly redeem points
    loyaltyIndex = LoyaltyLoginInteractive();
    if (loyaltyIndex != -1) {
        printf("Do you want to use your loyalty points for discount? (1=yes 0=no): ");
        int usePoints = 0;
        if (scanf("%d", &usePoints) == 1 && usePoints == 1) {
            while(getchar()!='\n');
            cartTotal = RedeemPointsByIndex(cartTotal, loyaltyIndex);
        } else {
            while(getchar()!='\n');
        }
    }

    //Voucher prompt
    printf("We are offering promo code 'Eid2025' for 25%% off. Use it? (1=yes 0=no): ");
    if (scanf("%d", &useVoucher) == 1 && useVoucher == 1) {
        cartTotal *= 0.75f;
        strcpy(voucherStr, "Eid2025");
        printf("Voucher applied. New final total: %.2f\n", cartTotal);
    }
    while(getchar()!='\n');

    //Award points, Save records, Display Invoice, Record History, Reset session
    
    if (loyaltyIndex != -1) {
        AwardPointsByIndex(cartTotal, loyaltyIndex);
    }

    displayInvoice(cartSubtotal, cartSubtotal - cartTotal, cartTotal, loyaltyIndex, voucherStr);
    
    saveInventory();
    saveSale(customerName, CNIC, cartTotal, (loyaltyIndex != -1) ? 1 : 0, voucherStr);

    printf("Checkout complete. Total paid: %.2f\n", cartTotal);
    
    // After checkout
    recordDailyTransaction(cartTotal); // saves to in-memory dailyTransactions
    saveTransactionToFile(&dailyTransactions[transactionCount - 1]); // append to sales.txt

    //Customer Logout/Session Reset
    resetCustomerSession();
    
    //Prompt cashier for next action
    return postCheckoutPrompt();

}

// Search product by id
void productSearchById() {
    int code;
    printf("Enter product code to search: ");
    if (scanf("%d", &code) != 1) { while(getchar()!='\n'); return; }
    while(getchar()!='\n');

    int idx = findInventoryIndexById(code);
    if (idx == -1) {
        printf("Product not found.\n");
    } else {
        printf("Code: %d | Name: %s | Sector: %s | Stock: %d | Price: %d\n", 
               inventory[idx].id, inventory[idx].name, inventory[idx].sector, inventory[idx].quantity, inventory[idx].price);
    }
}

// Delete product by id
void deleteProductById() {
    // Check if empty first
    if (numProducts == 0) {
        printf("No products available in stocks to delete\n");
        return;
    }
    // ---------------------------------

    int code;
    printf("Enter product code to delete: ");
    if (scanf("%d", &code) != 1) { while(getchar()!='\n'); return; }
    while(getchar()!='\n');

    int idx = findInventoryIndexById(code);
    if (idx == -1) { printf("Product not found.\n"); return; }

    for (int i = idx; i < numProducts - 1; i++) {
        inventory[i] = inventory[i+1];
    }
    numProducts--;
    
    // logic to safely resize or clear
    if (numProducts > 0) {
        Product *tmp = realloc(inventory, numProducts * sizeof(Product));
        if (tmp) inventory = tmp;
    } else {
        free(inventory);
        inventory = NULL;
    }

    saveInventory();
    printf("Product deleted.\n");
}
// Low stock detection
void checkLowStock() {
    int threshold;
    printf("Enter threshold for low stock: ");
    if (scanf("%d", &threshold) != 1) { while(getchar()!='\n'); return; }
    while(getchar()!='\n');
    printf("Products with stock less than %d:\n", threshold);
    for (int i = 0; i < numProducts; i++) {
        if (inventory[i].quantity < threshold) {
            printf("Code %d | Name: %s | Sector: %s | Stock: %d | Price: %d\n", inventory[i].id, inventory[i].name, inventory[i].sector, inventory[i].quantity, inventory[i].price);
        }
    }
}

// -------------------- Main and Menu --------------------

int main() {
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif

    // Sales user login required to start cashier session
    printf("Sales user login required.\n");
    if (!salesUserLogin()) {
        printf("Exiting program due to failed sales login.\n");
        return 0;
    }

    // Load inventory and loyalty data
    loadInventory();
    LoadLoyaltyCustomersFromFile();


    int choice;
    while (1) {
        printf("\nMain Menu:\n");
        printf("1. Add items to cart / Checkout\n");
        printf("2. Display all products\n");
        printf("3. Display products by sector\n");
        printf("4. Search product by code\n");
        printf("5. Delete product by code\n");
        printf("6. Add product to inventory\n");
        printf("7. Check low stock\n");
        printf("8. Display transaction history\n");
        printf("9. Save & Exit\n");
        printf("Enter your choice: ");
        if (scanf("%d", &choice) != 1) { while(getchar()!='\n'); break; }
        while(getchar()!='\n');

        switch(choice) {
            case 1: {
                int nextAction = cartAndCheckoutFlow();
                if (nextAction == 1) {
                    // Start new customer session
                    printf("\n--- Starting New Customer Transaction ---\n");
                    continue;
                } else if (nextAction == 0) {
                    choice = 9;
                    goto save_and_exit;
                }
                break;
            }
            case 2:
                displayInventoryTable();
                break;
            case 3:
                displayInventoryBySector();
                break;
            case 4:
                productSearchById();
                break;
            case 5:
                deleteProductById();
                break;
            case 6: {
                int id, qty, price;
                char prodName[50];
                char prodSector[20];

                printf("Enter product code: ");
                if (scanf("%d", &id) != 1) { 
                    while(getchar() != '\n'); 
                    break; 
                }
                while(getchar() != '\n'); // Clear leftover newline

                int idx = findInventoryIndexById(id);

                if (idx != -1) {
                    // Existing product only ask for quantity
                    printf("Product exists: %s (%s). Current stock: %d, Price: %d\n",
                        inventory[idx].name, inventory[idx].sector, inventory[idx].quantity, inventory[idx].price);

                    printf("Enter quantity to add: ");
                    if (scanf("%d", &qty) != 1) { 
                        while(getchar() != '\n'); 
                        break; 
                    }
                    while(getchar() != '\n');

                    // Update existing product using existing name, sector, and price
                    addOrUpdateProduct(id, inventory[idx].name, inventory[idx].sector, qty, inventory[idx].price);

                } else {
                    // New product ask for full details
                    printf("Enter product name(Use underscore instead of spaces): ");
                    fgets(prodName, sizeof(prodName), stdin);
                    prodName[strcspn(prodName, "\n")] = 0;

                    printf("Enter product sector (e.g., Dairy): ");
                    fgets(prodSector, sizeof(prodSector), stdin);
                    prodSector[strcspn(prodSector, "\n")] = 0;

                    printf("Enter quantity: ");
                    if (scanf("%d", &qty) != 1) { 
                        while(getchar() != '\n'); 
                        break; 
                    }

                    printf("Enter price: ");
                    if (scanf("%d", &price) != 1) { 
                        while(getchar() != '\n'); 
                        break; 
                    }
                    while(getchar() != '\n');

                    addOrUpdateProduct(id, prodName, prodSector, qty, price);
                }

                break;
            }


            case 7:
                checkLowStock();
                break;
            case 8:
                showTransactionHistoryMenu();
                 break;

            case 9:
                save_and_exit:
                // Save inventory & loyalty and exit
                saveInventory();
                SaveAllLoyaltyCustomersToFile();
                printf("Saved and exiting. Goodbye.\n");
                if (inventory) free(inventory);
                if (cartItems) free(cartItems);
                return 0;
            default:
                printf("Invalid choice. Try again.\n");
        }
    }

    if (inventory) free(inventory);
    if (cartItems) free(cartItems);
    return 0;
}