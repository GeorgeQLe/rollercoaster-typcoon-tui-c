#include <string.h>
#include "finance.h"
#include "game.h"
#include "rides.h"

void finance_init(Finances *fin, int starting_cash, int max_loan) {
    memset(fin, 0, sizeof(Finances));
    fin->cash = starting_cash;
    fin->loan = 0;
    fin->loan_interest = 5;  // 5% interest
    fin->park_value = starting_cash;
    fin->company_value = starting_cash;
    for (int i = 0; i < 12; i++) {
        fin->monthly_profit[i] = 0;
    }
    (void)max_loan;  // Store in scenario if needed
}

void finance_update(Game *game) {
    // Daily updates - not much to do here
    (void)game;
}

void finance_add_income(Game *game, int amount, const char *category) {
    game->finances.cash += amount;
    game->finances.total_income += amount;

    if (strcmp(category, "ride") == 0) {
        game->finances.ride_income += amount;
    } else if (strcmp(category, "shop") == 0) {
        game->finances.shop_income += amount;
    } else if (strcmp(category, "entrance") == 0) {
        game->finances.entrance_income += amount;
    }
}

void finance_add_expense(Game *game, int amount, const char *category) {
    game->finances.cash -= amount;
    game->finances.total_expenses += amount;

    if (strcmp(category, "ride_running") == 0) {
        game->finances.ride_running_costs += amount;
    } else if (strcmp(category, "staff") == 0) {
        game->finances.staff_costs += amount;
    } else if (strcmp(category, "marketing") == 0) {
        game->finances.marketing_cost += amount;
    } else if (strcmp(category, "research") == 0) {
        game->finances.research_cost += amount;
    } else if (strcmp(category, "loan_interest") == 0) {
        game->finances.loan_interest_paid += amount;
    }
}

bool finance_can_afford(Game *game, int amount) {
    return game->finances.cash >= amount;
}

bool finance_spend(Game *game, int amount) {
    if (!finance_can_afford(game, amount)) return false;
    game->finances.cash -= amount;
    game->finances.total_expenses += amount;
    return true;
}

void finance_take_loan(Game *game, int amount) {
    int max_additional = 10000 - game->finances.loan;
    if (amount > max_additional) {
        amount = max_additional;
    }
    if (amount <= 0) return;

    game->finances.loan += amount;
    game->finances.cash += amount;
}

void finance_pay_loan(Game *game, int amount) {
    if (amount > game->finances.loan) {
        amount = game->finances.loan;
    }
    if (amount > game->finances.cash) {
        amount = game->finances.cash;
    }
    if (amount <= 0) return;

    game->finances.loan -= amount;
    game->finances.cash -= amount;
}

void finance_monthly_update(Game *game) {
    // Calculate monthly profit
    int profit = game->finances.total_income - game->finances.total_expenses;

    // Shift monthly profits
    for (int i = 11; i > 0; i--) {
        game->finances.monthly_profit[i] = game->finances.monthly_profit[i - 1];
    }
    game->finances.monthly_profit[0] = profit;

    // Apply loan interest
    if (game->finances.loan > 0) {
        int interest = (game->finances.loan * game->finances.loan_interest) / 1200;  // Monthly
        finance_add_expense(game, interest, "loan_interest");
    }

    // Reset monthly counters
    game->finances.ride_income = 0;
    game->finances.shop_income = 0;
    game->finances.entrance_income = 0;
    game->finances.ride_running_costs = 0;
    game->finances.staff_costs = 0;
    game->finances.marketing_cost = 0;
    game->finances.loan_interest_paid = 0;

    // Reset ride daily counters
    for (int i = 0; i < game->ride_count; i++) {
        if (game->rides[i].id >= 0) {
            game->rides[i].customers_today = 0;
            game->rides[i].income_today = 0;
        }
    }

    // Update park value
    game->finances.park_value = game->finances.cash + (game->ride_count * 1000);

    // Update company value
    game->finances.company_value = game->finances.park_value - game->finances.loan;
}

void finance_yearly_update(Game *game) {
    // Reset yearly totals
    game->finances.total_income = 0;
    game->finances.total_expenses = 0;
}

int finance_get_monthly_profit(Game *game) {
    return game->finances.monthly_profit[0];
}

int finance_get_yearly_profit(Game *game) {
    int total = 0;
    for (int i = 0; i < 12; i++) {
        total += game->finances.monthly_profit[i];
    }
    return total;
}
