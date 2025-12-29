#ifndef FINANCE_H
#define FINANCE_H

#include "game.h"

// Finance functions
void finance_init(Finances *fin, int starting_cash, int max_loan);
void finance_update(Game *game);
void finance_add_income(Game *game, int amount, const char *category);
void finance_add_expense(Game *game, int amount, const char *category);
bool finance_can_afford(Game *game, int amount);
bool finance_spend(Game *game, int amount);
void finance_take_loan(Game *game, int amount);
void finance_pay_loan(Game *game, int amount);
void finance_monthly_update(Game *game);
void finance_yearly_update(Game *game);
int finance_get_monthly_profit(Game *game);
int finance_get_yearly_profit(Game *game);

#endif // FINANCE_H
