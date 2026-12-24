const attackerTroopsInput = document.getElementById("attackerTroops");
const defenderTroopsInput = document.getElementById("defenderTroops");
const attackerDiceInput = document.getElementById("attackerDice");
const defenderDiceInput = document.getElementById("defenderDice");

const playbackModeInput = document.getElementById("playbackMode");
const playbackSpeedInput = document.getElementById("playbackSpeed");
const speedGroup = document.getElementById("speedGroup");

const startBattleButton = document.getElementById("startBattle");
const setupError = document.getElementById("setupError");

const battlePanel = document.getElementById("battlePanel");
const roundDisplay = document.getElementById("roundDisplay");
const roundCounter = document.getElementById("roundCounter");

const attackerRemaining = document.getElementById("attackerRemaining");
const defenderRemaining = document.getElementById("defenderRemaining");

const playbackControls = document.getElementById("playbackControls");
const pauseButton = document.getElementById("pauseButton");
const nextButton = document.getElementById("nextButton");
const playbackStatus = document.getElementById("playbackStatus");

const battleResult = document.getElementById("battleResult");
const winnerText = document.getElementById("winnerText");
const resultSummary = document.getElementById("resultSummary");

let currentBattle = null;
let currentRoundIndex = 0;
let isPaused = false;
let playbackTimer = null;


// Update available dice based on the number of troops.
function updateDiceOptions() {
    const attackerTroops = Number(attackerTroopsInput.value);
    const defenderTroops = Number(defenderTroopsInput.value);

    const maxAttackerDice = Math.max(
        1,
        Math.min(3, attackerTroops - 1)
    );

    const maxDefenderDice = Math.max(
        1,
        Math.min(2, defenderTroops)
    );

    updateSelectOptions(attackerDiceInput, maxAttackerDice);
    updateSelectOptions(defenderDiceInput, maxDefenderDice);

    document.getElementById("attackerHint").textContent =
        `Maximum ${maxAttackerDice} attack dice. One troop must remain behind.`;

    document.getElementById("defenderHint").textContent =
        `Maximum ${maxDefenderDice} defense dice.`;
}


function updateSelectOptions(select, maximum) {
    for (const option of select.options) {
        const value = Number(option.value);
        option.disabled = value > maximum;
    }

    if (Number(select.value) > maximum) {
        select.value = String(maximum);
    }
}


// Show or hide the speed control depending on the selected mode.
playbackModeInput.addEventListener("change", () => {
    speedGroup.classList.toggle(
        "hidden",
        playbackModeInput.value === "instant"
    );
});

attackerTroopsInput.addEventListener("input", updateDiceOptions);
defenderTroopsInput.addEventListener("input", updateDiceOptions);

updateDiceOptions();


// Stop any scheduled playback.
function stopPlaybackTimer() {
    if (playbackTimer !== null) {
        clearTimeout(playbackTimer);
        playbackTimer = null;
    }
}


// Start a new battle request.
startBattleButton.addEventListener("click", startBattle);

async function startBattle() {
    stopPlaybackTimer();

    setupError.textContent = "";

    const requestBody = {
        attackerTroops: Number(attackerTroopsInput.value),
        defenderTroops: Number(defenderTroopsInput.value),
        attackerDice: Number(attackerDiceInput.value),
        defenderDice: Number(defenderDiceInput.value)
    };

    if (
        !Number.isInteger(requestBody.attackerTroops) ||
        requestBody.attackerTroops < 2 ||
        requestBody.attackerTroops > 1000
    ) {
        setupError.textContent =
            "Attacker troops must be a whole number between 2 and 1000.";
        return;
    }

    if (
        !Number.isInteger(requestBody.defenderTroops) ||
        requestBody.defenderTroops < 1 ||
        requestBody.defenderTroops > 1000
    ) {
        setupError.textContent =
            "Defender troops must be a whole number between 1 and 1000.";
        return;
    }

    startBattleButton.disabled = true;
    startBattleButton.textContent = "SIMULATING BATTLE...";

    battlePanel.classList.remove("hidden");
    roundDisplay.innerHTML = '<p class="empty-state">The armies are preparing for battle...</p>';
    battleResult.classList.add("hidden");
    playbackControls.classList.add("hidden");

    try {
        const response = await fetch("/api/battle", {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify(requestBody)
        });

        const result = await response.json();

        if (!response.ok) {
            throw new Error(result.error || "The battle request failed.");
        }

        if (!Array.isArray(result.rounds) || result.rounds.length === 0) {
            throw new Error("The battle engine returned no battle rounds.");
        }

        currentBattle = result;
        currentRoundIndex = 0;
        isPaused = false;

        attackerRemaining.textContent = requestBody.attackerTroops;
        defenderRemaining.textContent = requestBody.defenderTroops;
        roundCounter.textContent = "ROUND 0";

        if (playbackModeInput.value === "instant") {
            showAllRounds();
        } else {
            playbackControls.classList.remove("hidden");
            showNextRound();
            scheduleNextRound();
        }

    } catch (error) {
        setupError.textContent = error.message;
        roundDisplay.innerHTML =
            '<p class="empty-state">Unable to load the battle.</p>';
    } finally {
        startBattleButton.disabled = false;
        startBattleButton.innerHTML = "<span>⚔</span> ROLL BATTLE";
    }
}


// Create the HTML for one round of battle.
function createRoundCard(round, index) {
    const attackerDice = round.attackerRolls
        .map((value, diceIndex) =>
            `<span class="die ${diceIndex === 0 ? "die-top" : ""}">${value}</span>`
        )
        .join("");

    const defenderDice = round.defenderRolls
        .map((value, diceIndex) =>
            `<span class="die ${diceIndex === 0 ? "die-top" : ""}">${value}</span>`
        )
        .join("");

    const card = document.createElement("article");
    card.className = "round-card";

    card.innerHTML = `
        <h3>ROUND ${index + 1}</h3>

        <div class="dice-grid">
            <div class="dice-side">
                <p>ATTACKER ROLLS</p>
                <div class="dice-list">${attackerDice}</div>
            </div>

            <div class="dice-side">
                <p>DEFENDER ROLLS</p>
                <div class="dice-list">${defenderDice}</div>
            </div>
        </div>

        <div class="loss-summary">
            <span>Attacker lost: <strong>${round.attackerLosses}</strong></span>
            <span>Defender lost: <strong>${round.defenderLosses}</strong></span>
        </div>

        <div class="troop-summary">
            Troops remaining — Attacker: ${round.attackerTroopsRemaining}
            | Defender: ${round.defenderTroopsRemaining}
        </div>
    `;

    return card;
}


// Display one additional round.
function showNextRound() {
    if (!currentBattle || currentRoundIndex >= currentBattle.rounds.length) {
        finishBattle();
        return;
    }

    const round = currentBattle.rounds[currentRoundIndex];

    roundDisplay.appendChild(createRoundCard(round, currentRoundIndex));

    attackerRemaining.textContent = round.attackerTroopsRemaining;
    defenderRemaining.textContent = round.defenderTroopsRemaining;

    currentRoundIndex++;

    roundCounter.textContent =
        `ROUND ${currentRoundIndex} / ${currentBattle.rounds.length}`;

    if (currentRoundIndex >= currentBattle.rounds.length) {
        finishBattle();
    }
}


// Schedule the next automatic round.
function scheduleNextRound() {
    stopPlaybackTimer();

    if (isPaused || !currentBattle) {
        return;
    }

    if (currentRoundIndex >= currentBattle.rounds.length) {
        finishBattle();
        return;
    }

    const delay = Number(playbackSpeedInput.value);

    playbackTimer = setTimeout(() => {
        showNextRound();

        if (currentRoundIndex < currentBattle.rounds.length && !isPaused) {
            scheduleNextRound();
        }
    }, delay);

    playbackStatus.textContent = "Playing";
}


// Pause or resume automatic playback.
pauseButton.addEventListener("click", () => {
    if (!currentBattle) return;

    if (isPaused) {
        isPaused = false;
        pauseButton.textContent = "Ⅱ Pause";
        scheduleNextRound();
    } else {
        isPaused = true;
        stopPlaybackTimer();
        pauseButton.textContent = "▶ Resume";
        playbackStatus.textContent = "Paused";
    }
});


// Manually reveal the next round and pause automatic playback.
nextButton.addEventListener("click", () => {
    if (!currentBattle) return;

    isPaused = true;
    stopPlaybackTimer();

    pauseButton.textContent = "▶ Resume";
    playbackStatus.textContent = "Manual playback";

    showNextRound();
});


// Display every round immediately.
function showAllRounds() {
    roundDisplay.innerHTML = "";

    currentBattle.rounds.forEach((round, index) => {
        roundDisplay.appendChild(createRoundCard(round, index));
    });

    const finalRound = currentBattle.rounds[currentBattle.rounds.length - 1];

    attackerRemaining.textContent = finalRound.attackerTroopsRemaining;
    defenderRemaining.textContent = finalRound.defenderTroopsRemaining;

    roundCounter.textContent =
        `ALL ${currentBattle.rounds.length} ROUNDS`;

    finishBattle();
}


// Display the final result.
function finishBattle() {
    stopPlaybackTimer();

    if (!currentBattle) return;

    const attackerWon = currentBattle.winner === "attacker";

    winnerText.textContent = attackerWon
        ? "⚔ Attacker Victory!"
        : "🛡 Defender Victory!";

    resultSummary.textContent =
        `Attacker: ${currentBattle.attackerTroopsRemaining} troops remaining. ` +
        `Defender: ${currentBattle.defenderTroopsRemaining} troops remaining.`;

    battleResult.classList.remove("hidden");

    playbackControls.classList.add("hidden");
    playbackStatus.textContent = "Complete";
}
