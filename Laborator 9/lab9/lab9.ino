#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C display(0x20, 16, 2);

struct Product {
  String name;
  int price;
  int available;
  int quantity;
};

Product inventory[] = {
  {"Coffee", 12, 8, 0},
  {"Tea", 7, 15, 0},
  {"Cookies", 9, 6, 0},
  {"Juice", 6, 12, 0},
  {"Chocolate", 11, 9, 0}
};

const int size = 5;

int selected = 0;
bool shopping = false;

// Calculate the cost of all selected items
int getBalance() {
  int sum = 0;

  for (int i = 0; i < size; i++) {
    sum += inventory[i].price * inventory[i].quantity;
  }

  return sum;
}

// Refresh the information on the LCD
void refreshScreen() {
  display.clear();

  Product &item = inventory[selected];

  display.setCursor(0, 0);
  display.print(item.name);
  display.print(" $");
  display.print(item.price);

  display.setCursor(0, 1);

  if (shopping) {
    display.print("Q:");
    display.print(item.quantity);
    display.print(" Sum:$");
    display.print(getBalance());
  } else {
    display.print("Available: ");
    display.print(item.available);
  }
}

// Add a product to the basket or refill the shelf
void increaseAmount() {
  Product &item = inventory[selected];

  if (!shopping) {
    item.available++;
    return;
  }

  if (item.available == 0) {
    display.clear();
    display.print("Item sold out!");
    delay(1000);
    return;
  }

  item.available--;
  item.quantity++;
}

// Return an item to the shelf or reduce the stock
void decreaseAmount() {
  Product &item = inventory[selected];

  if (!shopping) {
    if (item.available > 0) {
      item.available--;
    }
    return;
  }

  if (item.quantity > 0) {
    item.quantity--;
    item.available++;
  }
}

// Show the purchases and complete the transaction
void checkout() {
  int amount = getBalance();

  display.clear();

  if (amount == 0) {
    display.print("Basket is empty");
    Serial.println("No items selected.");
    delay(1200);
    return;
  }

  Serial.println("--- PURCHASE SUMMARY ---");

  for (int i = 0; i < size; i++) {
    Product &item = inventory[i];

    if (item.quantity == 0) continue;

    int cost = item.quantity * item.price;

    display.clear();
    display.print(item.name);

    display.setCursor(0, 1);
    display.print(item.quantity);
    display.print(" x $");
    display.print(item.price);
    display.print(" = $");
    display.print(cost);

    Serial.print(item.name);
    Serial.print(" x ");
    Serial.print(item.quantity);
    Serial.print(" = $");
    Serial.println(cost);

    delay(1200);

    item.quantity = 0;
  }

  Serial.print("Amount due: $");
  Serial.println(amount);
  Serial.println("------------------------");

  display.clear();
  display.print("Payment: $");
  display.print(amount);

  display.setCursor(0, 1);
  display.print("See you soon!");

  delay(2000);

  selected = 0;
  shopping = true;
}

void setup() {
  Serial.begin(9600);

  display.init();
  display.backlight();

  display.print("Mini Market");
  display.setCursor(0, 1);
  display.print("Welcome!");

  Serial.println("=== MINI MARKET ===");
  Serial.println("a - Previous item");
  Serial.println("d - Next item");
  Serial.println("+ - Add one");
  Serial.println("- - Remove one");
  Serial.println("m - Change mode");
  Serial.println("c - Checkout");

  delay(1500);
  refreshScreen();
}

void loop() {
  if (!Serial.available()) return;

  char command = Serial.read();

  switch (command) {
    case 'a':
      selected = (selected + size - 1) % size;
      break;

    case 'd':
      selected = (selected + 1) % size;
      break;

    case '+':
      increaseAmount();
      break;

    case '-':
      decreaseAmount();
      break;

    case 'm':
      shopping = !shopping;
      break;

    case 'c':
      checkout();
      break;

    default:
      return;
  }

  refreshScreen();
}