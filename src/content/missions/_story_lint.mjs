// Moved: every mission now goes through one walker, tools/lint-missions.mjs. This runs it for the story only.
process.argv.push('story_','--warn','--stats');await import('../../../tools/lint-missions.mjs');
