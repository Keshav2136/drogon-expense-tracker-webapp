-- Schema for optional Postgres persistence (see README).
-- The app also runs this DDL itself on startup; this file is for
-- docker-compose init and for hosted Postgres (e.g. Supabase SQL editor).
-- Ids are assigned by the app (single instance), hence no SERIAL/IDENTITY.

CREATE TABLE IF NOT EXISTS expenses (
    id           BIGINT PRIMARY KEY,
    title        TEXT NOT NULL,
    category     TEXT NOT NULL,
    amount_cents BIGINT NOT NULL CHECK (amount_cents > 0),
    expense_date DATE NOT NULL
);
