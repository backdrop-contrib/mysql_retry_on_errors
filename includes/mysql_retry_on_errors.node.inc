<?php

/**
 * Saves nodes, and retries if there is a temporary database error.
 */
class MysqlRetryOnErrorsNodeStorageController extends NodeStorageController {
  use MysqlRetryOnErrorsSaveTrait;
}
