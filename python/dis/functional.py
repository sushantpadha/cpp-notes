from enum import Enum

class OrderType(Enum):
    BUY  = 0
    SELL = 1

class Order:
    def __init__(self, id_: int, type_: OrderType, vol_: int):
        self.id_ = id_
        self.type_ = type_
        self.vol_ = vol_
    
    def get_type(self):
        return self.type_
    
    def get_vol(self):
        return self.vol_
    
    def get_id(self):
        return self.id_


def generate_orders():
    order_list = []
    order_list.append(Order(1, OrderType.BUY, 100))
    order_list.append(Order(2, OrderType.BUY, 150))
    order_list.append(Order(3, OrderType.BUY, 200))
    order_list.append(Order(4, OrderType.SELL, 100))
    order_list.append(Order(5, OrderType.SELL, 250))
    order_list.append(Order(6, OrderType.SELL, 250))
    return order_list

def process_orders(orderList):
    VOL_THRESHOLD = 150
    # is_buy = lambda o: o.get_type() == OrderType.BUY
    def is_buy(o): return o.get_type() == OrderType.BUY
    def is_big_enough(o): return o.get_vol() >= VOL_THRESHOLD
    
    # total = sum(map(Order.get_vol, filter(is_big_enough, filter(is_buy, orderList))))
    
    total = 0
    for o in orderList:
        if o.get_type() == OrderType.BUY and o.get_vol() >= VOL_THRESHOLD:
            total += o.get_vol()
    
    return total
    
    
def main():
    order_list = generate_orders()
    total     = process_orders(order_list)
    print(f"Total: {total}")
    return


if __name__ == "__main__":
    main()