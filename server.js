
const express = require("express");
const { spawn } = require("child_process");
const path = require("path");

const app = express();
const PORT = process.env.PORT || 3000;

// Allow the server to read JSON request bodies.
app.use(express.json());

// Serve website files from the public folder.
app.use(express.static(path.join(__dirname, "public")));

const battleExecutable = path.join(__dirname, "risk_roller.exe");

// Basic health-check endpoint.
app.get("/api/health", (req, res) => {
    res.json({
        status: "ok",
        message: "Risk Roller API is running."
    });
});

// Run a battle using the C++ engine.
app.post("/api/battle", (req, res) => {
    const {
        attackerTroops,
        defenderTroops,
        attackerDice,
        defenderDice
    } = req.body || {};

    // Validate all inputs before launching the C++ process.
    const inputs = [
        attackerTroops,
        defenderTroops,
        attackerDice,
        defenderDice
    ];

    const allValidIntegers = inputs.every(
        value => Number.isSafeInteger(value)
    );

    if (!allValidIntegers) {
        return res.status(400).json({
            error: "All battle settings must be whole numbers."
        });
    }

    if (attackerTroops < 2) {
        return res.status(400).json({
            error: "The attacker needs at least 2 troops to attack."
        });
    }

    if (defenderTroops < 1) {
        return res.status(400).json({
            error: "The defender needs at least 1 troop."
        });
    }

    if (attackerDice < 1 || attackerDice > 3) {
        return res.status(400).json({
            error: "The attacker must select between 1 and 3 dice."
        });
    }

    if (defenderDice < 1 || defenderDice > 2) {
        return res.status(400).json({
            error: "The defender must select between 1 and 2 dice."
        });
    }

    // Start the C++ executable without using a shell.
    const battleProcess = spawn(battleExecutable, [
        String(attackerTroops),
        String(defenderTroops),
        String(attackerDice),
        String(defenderDice)
    ]);

    let output = "";
    let errorOutput = "";
    let responseSent = false;

    battleProcess.stdout.setEncoding("utf8");
    battleProcess.stderr.setEncoding("utf8");

    battleProcess.stdout.on("data", chunk => {
        output += chunk;
    });

    battleProcess.stderr.on("data", chunk => {
        errorOutput += chunk;
    });

    battleProcess.on("error", error => {
        if (responseSent) return;
        responseSent = true;

        console.error("Could not start C++ engine:", error);

        res.status(500).json({
            error: "The battle engine could not be started."
        });
    });

    battleProcess.on("close", exitCode => {
        if (responseSent) return;
        responseSent = true;

        if (exitCode !== 0) {
            console.error("C++ engine error:", errorOutput);

            return res.status(500).json({
                error: "The battle engine failed to run."
            });
        }

        try {
            const battleResult = JSON.parse(output);
            return res.json(battleResult);
        } catch (error) {
            console.error("Invalid JSON from C++ engine:", output);

            return res.status(500).json({
                error: "The battle engine returned an invalid result."
            });
        }
    });
});

// Handle malformed JSON request bodies.
app.use((error, req, res, next) => {
    if (error instanceof SyntaxError && error.status === 400 && "body" in error) {
        return res.status(400).json({
            error: "The request body must contain valid JSON."
        });
    }

    next(error);
});

app.listen(PORT, () => {
    console.log(`Risk Roller server running at http://localhost:${PORT}`);
});
